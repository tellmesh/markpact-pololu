package main

import (
	"bytes"
	"context"
	"encoding/binary"
	"encoding/json"
	"errors"
	"flag"
	"fmt"
	"io"
	"log"
	"net"
	"net/http"
	"net/url"
	"os"
	"os/exec"
	"path/filepath"
	"regexp"
	"strconv"
	"strings"
	"sync"
	"time"
)

type CallRequest struct {
	URI        string         `json:"uri"`
	Payload    map[string]any `json:"payload"`
	Context    map[string]any `json:"context"`
	RequestID  string         `json:"request_id,omitempty"`
	ReplyTo    string         `json:"reply_to,omitempty"`
	TraceID    string         `json:"trace_id,omitempty"`
	DeadlineMs int64          `json:"deadline_ms,omitempty"`
}

type ErrorObject struct {
	Code    string         `json:"code"`
	Message string         `json:"message"`
	Details map[string]any `json:"details,omitempty"`
}

type CallResponse struct {
	OK        bool           `json:"ok"`
	Operation string         `json:"operation,omitempty"`
	Result    map[string]any `json:"result,omitempty"`
	Error     *ErrorObject   `json:"error,omitempty"`
	Trace     map[string]any `json:"trace,omitempty"`
}

type Server struct {
	Ticcmd     string
	Serial     string
	MockOnly   bool
	MaxSteps   int64
	CmdTimeout time.Duration
	ExecMu     sync.Mutex
}

type ParsedURI struct {
	Device string
	Axis   string
	Kind   string
	Action string
}

func main() {
	listen := flag.String("listen", ":8791", "HTTP listen address")
	ticcmd := flag.String("ticcmd", getenvDefault("TICCMD", "ticcmd"), "path to Pololu ticcmd executable")
	serial := flag.String("serial", os.Getenv("TIC_SERIAL"), "optional Tic serial number; passed to ticcmd -d")
	mock := flag.Bool("mock", false, "force mock mode; never runs ticcmd")
	maxSteps := flag.Int64("max-steps", 100000, "safety limit for absolute relative step delta")
	webDir := flag.String("web-dir", getenvDefault("URITIC_WEB_DIR", "src/web"), "directory containing index.html; empty disables static UI")
	mqttBroker := flag.String("mqtt-broker", os.Getenv("URITIC_MQTT_BROKER"), "optional MQTT broker, e.g. tcp://127.0.0.1:1883")
	mqttBase := flag.String("mqtt-base", getenvDefault("URITIC_MQTT_BASE", "tellmesh/tic-t249"), "MQTT topic base (canonical tellmesh/…)")
	mqttLegacyBase := flag.String("mqtt-legacy-base", getenvDefault("URITIC_MQTT_LEGACY_BASE", "uritic/tic-t249"), "optional legacy MQTT base subscribed for backward compatibility")
	mqttClientID := flag.String("mqtt-client-id", getenvDefault("URITIC_MQTT_CLIENT_ID", "uritic-host-"+hostnameShort()), "MQTT client id")
	flag.Parse()

	s := &Server{Ticcmd: *ticcmd, Serial: *serial, MockOnly: *mock, MaxSteps: *maxSteps, CmdTimeout: 20 * time.Second}

	mux := http.NewServeMux()
	mux.HandleFunc("/healthz", func(w http.ResponseWriter, r *http.Request) {
		writeJSON(w, http.StatusOK, map[string]any{"ok": true, "service": "uritic-host", "driver": "pololu-tic-t249", "transport": "usb-ticcmd", "mqtt_enabled": *mqttBroker != "", "uri_endpoint": "/uri/call", "routes_endpoint": "/uri/routes"})
	})
	mux.HandleFunc("/uri/call", s.handleCall)
	mux.HandleFunc("/uri/routes", handleRoutes)
	mux.HandleFunc("/uri/examples", handleExamples)
	mux.HandleFunc("/uri/contract", handleContract)
	mux.HandleFunc("/.well-known/markpact", handleContract)
	if *webDir != "" {
		if info, err := os.Stat(*webDir); err == nil && info.IsDir() {
			mux.Handle("/", http.FileServer(http.Dir(*webDir)))
			log.Printf("serving web UI from %s", *webDir)
		} else if abs, _ := filepath.Abs(*webDir); abs != "" {
			log.Printf("web UI disabled: %s not found", abs)
		}
	}

	if *mqttBroker != "" {
		go func() {
			mc := NewMinimalMQTTClient(*mqttBroker, *mqttClientID, *mqttBase, *mqttLegacyBase, s)
			mc.RunForever(context.Background())
		}()
	}

	log.Printf("uritic-host listening on %s, ticcmd=%q, serial=%q, mock=%v", *listen, *ticcmd, *serial, *mock)
	log.Fatal(http.ListenAndServe(*listen, corsMiddleware(mux)))
}

func handleRoutes(w http.ResponseWriter, r *http.Request) {
	if r.Method == http.MethodOptions {
		writeOptions(w)
		return
	}
	if r.Method != http.MethodGet {
		writeJSON(w, http.StatusMethodNotAllowed, errResp("method_not_allowed", "GET required", nil))
		return
	}
	writeJSON(w, http.StatusOK, map[string]any{
		"ok":              true,
		"scheme":          "stepper",
		"pack":            "pololu-tic-t249-stepper",
		"runtime_profile": getenvDefault("URITIC_RUNTIME_PROFILE", "docker-pc-usb-ticcmd"),
		"http":            map[string]any{"call": "POST /uri/call", "routes": "GET /uri/routes", "contract": "GET /.well-known/markpact"},
		"mqtt": map[string]any{
			"broker":          getenvDefault("URITIC_MQTT_BROKER", "tcp://mqtt:1883"),
			"base":            getenvDefault("URITIC_MQTT_BASE", "tellmesh/tic-t249"),
			"legacy_base":     getenvDefault("URITIC_MQTT_LEGACY_BASE", "uritic/tic-t249"),
			"legacy_call":     "<base>/call/<request-id>",
			"legacy_response": "<base>/response/<request-id>",
			"request":         "<base>/request with {request_id, reply_to, uri, payload, context}",
		},
		"capabilities": []map[string]any{
			{"id": "stepper.status", "uri": "stepper://{device}/axis/{axis}/query/status", "kind": "query", "side_effects": false, "approval": "not_required"},
			{"id": "stepper.enable", "uri": "stepper://{device}/axis/{axis}/command/enable", "kind": "command", "side_effects": true, "approval": "required"},
			{"id": "stepper.disable", "uri": "stepper://{device}/axis/{axis}/command/disable", "kind": "command", "side_effects": true, "approval": "required"},
			{"id": "stepper.stop", "uri": "stepper://{device}/axis/{axis}/command/stop", "kind": "command", "side_effects": true, "approval": "required"},
			{"id": "stepper.home", "uri": "stepper://{device}/axis/{axis}/command/home", "kind": "command", "side_effects": true, "approval": "required"},
			{"id": "stepper.move_relative", "uri": "stepper://{device}/axis/{axis}/command/move-relative", "kind": "command", "side_effects": true, "approval": "required"},
			{"id": "stepper.move_absolute", "uri": "stepper://{device}/axis/{axis}/command/move-absolute", "kind": "command", "side_effects": true, "approval": "required"},
		},
	})
}

func handleExamples(w http.ResponseWriter, r *http.Request) {
	if r.Method == http.MethodOptions {
		writeOptions(w)
		return
	}
	if r.Method != http.MethodGet {
		writeJSON(w, http.StatusMethodNotAllowed, errResp("method_not_allowed", "GET required", nil))
		return
	}
	writeJSON(w, http.StatusOK, map[string]any{
		"ok": true,
		"http_example": map[string]any{
			"method": "POST",
			"path":   "/uri/call",
			"body":   exampleMoveCall(),
		},
		"mqtt_legacy_example": map[string]any{
			"publish_topic":   getenvDefault("URITIC_MQTT_BASE", "uritic/tic-t249") + "/call/browser",
			"subscribe_topic": getenvDefault("URITIC_MQTT_BASE", "uritic/tic-t249") + "/response/browser",
			"body":            exampleMoveCall(),
		},
		"mqtt_request_reply_example": map[string]any{
			"publish_topic": getenvDefault("URITIC_MQTT_BASE", "uritic/tic-t249") + "/request",
			"body": map[string]any{
				"request_id": "browser",
				"reply_to":   getenvDefault("URITIC_MQTT_BASE", "uritic/tic-t249") + "/response/browser",
				"uri":        exampleMoveCall()["uri"],
				"payload":    exampleMoveCall()["payload"],
				"context":    exampleMoveCall()["context"],
			},
		},
	})
}

func handleContract(w http.ResponseWriter, r *http.Request) {
	if r.Method == http.MethodOptions {
		writeOptions(w)
		return
	}
	if r.Method != http.MethodGet {
		writeJSON(w, http.StatusMethodNotAllowed, errResp("method_not_allowed", "GET required", nil))
		return
	}
	writeJSON(w, http.StatusOK, map[string]any{
		"ok":         true,
		"apiVersion": "urisys.io/v1",
		"kind":       "UriPackRuntime",
		"metadata": map[string]any{
			"id":      "pololu-tic-t249-stepper",
			"runtime": getenvDefault("URITIC_RUNTIME_PROFILE", "docker-pc-usb-ticcmd"),
			"image":   getenvDefault("URITIC_IMAGE", "markpact/uritic-pc:0.1.0"),
		},
		"uri": map[string]any{
			"scheme":               "stepper",
			"default_example":      exampleMoveCall(),
			"http_call":            "POST /uri/call",
			"mqtt_ws_for_browser":  "ws://<host>:9001/mqtt",
			"mqtt_tcp_for_runtime": getenvDefault("URITIC_MQTT_BROKER", "tcp://mqtt:1883"),
		},
		"safety": map[string]any{
			"mutating_commands_require_context_approved":                             true,
			"dry_run_prevents_ticcmd_execution":                                      true,
			"real_usb_execution_requires_context_environment_real_and_dry_run_false": true,
		},
	})
}

func exampleMoveCall() map[string]any {
	return map[string]any{
		"uri":     "stepper://tic-t249/axis/x/command/move-relative",
		"payload": map[string]any{"steps": 100, "speed_sps": 200},
		"context": map[string]any{"approved": true, "dry_run": true, "environment": "mock"},
	}
}

func normalizeCallRequest(req *CallRequest) {
	if req.Payload == nil {
		req.Payload = map[string]any{}
	}
	if req.Context == nil {
		req.Context = map[string]any{}
	}
	if req.RequestID != "" && req.Context["request_id"] == nil {
		req.Context["request_id"] = req.RequestID
	}
	if req.ReplyTo != "" && req.Context["reply_to"] == nil {
		req.Context["reply_to"] = req.ReplyTo
	}
	if req.TraceID != "" && req.Context["trace_id"] == nil {
		req.Context["trace_id"] = req.TraceID
	}
	if req.DeadlineMs > 0 && req.Context["deadline_ms"] == nil {
		req.Context["deadline_ms"] = req.DeadlineMs
	}
}

func (s *Server) handleCall(w http.ResponseWriter, r *http.Request) {
	if r.Method == http.MethodOptions {
		w.WriteHeader(http.StatusNoContent)
		return
	}
	if r.Method != http.MethodPost {
		writeJSON(w, http.StatusMethodNotAllowed, errResp("method_not_allowed", "POST required", nil))
		return
	}
	defer r.Body.Close()

	var req CallRequest
	dec := json.NewDecoder(r.Body)
	dec.UseNumber()
	if err := dec.Decode(&req); err != nil {
		writeJSON(w, http.StatusBadRequest, errResp("bad_json", err.Error(), nil))
		return
	}
	normalizeCallRequest(&req)
	resp := s.Dispatch(r.Context(), req)
	status := http.StatusOK
	if !resp.OK && resp.Error != nil && resp.Error.Code == "bad_uri" {
		status = http.StatusBadRequest
	}
	writeJSON(w, status, resp)
}

func (s *Server) Dispatch(ctx context.Context, req CallRequest) CallResponse {
	s.ExecMu.Lock()
	defer s.ExecMu.Unlock()

	if req.Payload == nil {
		req.Payload = map[string]any{}
	}
	if req.Context == nil {
		req.Context = map[string]any{}
	}

	p, err := parseStepperURI(req.URI)
	if err != nil {
		return errResp("bad_uri", err.Error(), map[string]any{"uri": req.URI})
	}
	op := "stepper." + strings.ReplaceAll(p.Action, "-", "_")
	dryRun := boolFrom(req.Context, "dry_run") || strings.EqualFold(strFrom(req.Context, "environment"), "mock") || s.MockOnly
	approved := boolFrom(req.Context, "approved")

	trace := map[string]any{
		"device": p.Device, "axis": p.Axis, "kind": p.Kind, "action": p.Action,
		"dry_run": dryRun, "driver": "tic-t249", "runtime": "host-usb-ticcmd",
	}
	if v := strFrom(req.Context, "trace_id"); v != "" {
		trace["trace_id"] = v
	}
	if v := strFrom(req.Context, "request_id"); v != "" {
		trace["request_id"] = v
	}
	if v, ok := req.Context["deadline_ms"]; ok {
		trace["deadline_ms"] = v
	}

	if p.Kind == "command" && !approved {
		return CallResponse{OK: false, Operation: op, Error: &ErrorObject{Code: "approval_required", Message: "mutating stepper commands require context.approved=true"}, Trace: trace}
	}

	if p.Kind == "query" && p.Action == "status" {
		if dryRun || s.MockOnly {
			return CallResponse{OK: true, Operation: op, Result: map[string]any{"device": p.Device, "axis": p.Axis, "enabled": true, "position_steps": 0, "driver": "mock-tic-t249", "dry_run": dryRun}, Trace: trace}
		}
		out, stderr, err := s.runTiccmd(ctx, "--status")
		if err != nil {
			return ticErr(op, "ticcmd_status_failed", err, stderr, trace)
		}
		return CallResponse{OK: true, Operation: op, Result: map[string]any{"device": p.Device, "axis": p.Axis, "raw_status": out, "position_steps": parseCurrentPosition(out), "driver": "ticcmd-usb"}, Trace: trace}
	}

	if p.Kind != "command" {
		return errResp("unsupported_operation", "unsupported URI kind/action", trace)
	}

	switch p.Action {
	case "enable":
		return s.runCommandOrPlan(ctx, op, []string{"--energize", "--exit-safe-start"}, dryRun, map[string]any{"enabled": true}, trace)
	case "disable":
		return s.runCommandOrPlan(ctx, op, []string{"--deenergize"}, dryRun, map[string]any{"enabled": false}, trace)
	case "stop":
		return s.runCommandOrPlan(ctx, op, []string{"--halt-and-hold"}, dryRun, map[string]any{"stopped": true}, trace)
	case "home":
		direction := strings.ToLower(stringValue(req.Payload, "direction", "fwd"))
		if direction != "fwd" && direction != "rev" {
			return errResp("bad_payload", "home direction must be fwd or rev", trace)
		}
		return s.runCommandOrPlan(ctx, op, []string{"--home", direction}, dryRun, map[string]any{"homing": true, "direction": direction}, trace)
	case "move-absolute":
		target, err := intValue(req.Payload, "position", "target", "steps")
		if err != nil {
			return errResp("bad_payload", "move-absolute requires payload.position", trace)
		}
		args, result := s.moveArgs(req.Payload, target)
		return s.runCommandOrPlan(ctx, op, args, dryRun, result, trace)
	case "move-relative":
		steps, err := intValue(req.Payload, "steps")
		if err != nil {
			return errResp("bad_payload", "move-relative requires numeric payload.steps", trace)
		}
		if abs64(steps) > s.MaxSteps {
			return errResp("limit_exceeded", fmt.Sprintf("steps=%d exceeds max_steps=%d", steps, s.MaxSteps), trace)
		}
		var current int64
		if dryRun {
			current = 0
		} else {
			out, stderr, err := s.runTiccmd(ctx, "--status")
			if err != nil {
				return ticErr(op, "ticcmd_status_failed", err, stderr, trace)
			}
			current = parseCurrentPosition(out)
		}
		target := current + steps
		args, result := s.moveArgs(req.Payload, target)
		result["relative_steps"] = steps
		result["start_position_steps"] = current
		return s.runCommandOrPlan(ctx, op, args, dryRun, result, trace)
	default:
		return errResp("unsupported_operation", "unsupported stepper command", trace)
	}
}

func (s *Server) moveArgs(payload map[string]any, target int64) ([]string, map[string]any) {
	args := []string{"--energize", "--exit-safe-start"}
	res := map[string]any{"target_position_steps": target}
	if speed, err := intValue(payload, "speed_sps"); err == nil && speed > 0 {
		v := clamp64(speed*10000, 0, 500000000)
		args = append(args, "--max-speed", strconv.FormatInt(v, 10))
		res["speed_sps"] = speed
		res["tic_max_speed_units"] = v
	}
	if accel, err := intValue(payload, "accel_sps2", "acceleration_sps2"); err == nil && accel > 0 {
		v := clamp64(accel*100, 100, 2147483647)
		args = append(args, "--max-accel", strconv.FormatInt(v, 10))
		res["accel_sps2"] = accel
		res["tic_max_accel_units"] = v
	}
	args = append(args, "--position", strconv.FormatInt(target, 10))
	return args, res
}

func (s *Server) runCommandOrPlan(ctx context.Context, op string, args []string, dryRun bool, result map[string]any, trace map[string]any) CallResponse {
	result["dry_run"] = dryRun
	result["executed"] = !dryRun
	result["planned_args"] = args
	if dryRun || s.MockOnly {
		return CallResponse{OK: true, Operation: op, Result: result, Trace: trace}
	}
	stdout, stderr, err := s.runTiccmd(ctx, args...)
	if err != nil {
		return ticErr(op, "ticcmd_command_failed", err, stderr, trace)
	}
	result["stdout"] = stdout
	if strings.TrimSpace(stderr) != "" {
		result["stderr"] = stderr
	}
	return CallResponse{OK: true, Operation: op, Result: result, Trace: trace}
}

func (s *Server) runTiccmd(parent context.Context, args ...string) (stdout string, stderr string, err error) {
	ctx, cancel := context.WithTimeout(parent, s.CmdTimeout)
	defer cancel()

	fullArgs := []string{}
	if s.Serial != "" {
		fullArgs = append(fullArgs, "-d", s.Serial)
	}
	fullArgs = append(fullArgs, args...)
	cmd := exec.CommandContext(ctx, s.Ticcmd, fullArgs...)
	var outb, errb bytes.Buffer
	cmd.Stdout = &outb
	cmd.Stderr = &errb
	if err := cmd.Run(); err != nil {
		if errors.Is(ctx.Err(), context.DeadlineExceeded) {
			return outb.String(), errb.String(), fmt.Errorf("ticcmd timeout after %s", s.CmdTimeout)
		}
		return outb.String(), errb.String(), err
	}
	return outb.String(), errb.String(), nil
}

// Minimal MQTT 3.1.1 client, QoS0 only. It is deliberately stdlib-only so the
// RPi3/Windows/Linux binary can be cross-compiled without external modules.
type MinimalMQTTClient struct {
	Broker     string
	ClientID   string
	Base       string
	LegacyBase string
	Server     *Server
	conn       net.Conn
	mu         sync.Mutex
}

func (m *MinimalMQTTClient) topicBases() []string {
	seen := map[string]struct{}{}
	var out []string
	for _, base := range []string{strings.Trim(m.Base, "/"), strings.Trim(m.LegacyBase, "/")} {
		if base == "" {
			continue
		}
		if _, ok := seen[base]; ok {
			continue
		}
		seen[base] = struct{}{}
		out = append(out, base)
	}
	return out
}

type MQTTCallEnvelope struct {
	RequestID string         `json:"request_id,omitempty"`
	ReplyTo   string         `json:"reply_to,omitempty"`
	URI       string         `json:"uri"`
	Payload   map[string]any `json:"payload"`
	Context   map[string]any `json:"context"`
}

func NewMinimalMQTTClient(broker, clientID, base, legacyBase string, server *Server) *MinimalMQTTClient {
	return &MinimalMQTTClient{
		Broker:     broker,
		ClientID:   clientID,
		Base:       strings.Trim(base, "/"),
		LegacyBase: strings.Trim(legacyBase, "/"),
		Server:     server,
	}
}

func (m *MinimalMQTTClient) RunForever(ctx context.Context) {
	for {
		if err := m.run(ctx); err != nil {
			log.Printf("mqtt disconnected: %v", err)
		}
		select {
		case <-ctx.Done():
			return
		case <-time.After(3 * time.Second):
		}
	}
}

func (m *MinimalMQTTClient) run(ctx context.Context) error {
	addr, err := mqttTCPAddr(m.Broker)
	if err != nil {
		return err
	}
	conn, err := net.DialTimeout("tcp", addr, 8*time.Second)
	if err != nil {
		return err
	}
	defer conn.Close()
	m.conn = conn
	if err := m.connect(); err != nil {
		return err
	}
	for _, base := range m.topicBases() {
		if err := m.subscribe(base + "/call/#"); err != nil {
			return err
		}
		if err := m.subscribe(base + "/request"); err != nil {
			return err
		}
	}
	log.Printf("mqtt connected broker=%s bases=%v response=<base>/response or reply_to", addr, m.topicBases())
	go m.pingLoop(ctx)
	for {
		pt, payload, err := readMQTTPacket(conn)
		if err != nil {
			return err
		}
		switch pt >> 4 {
		case 3: // PUBLISH
			topic, body, err := decodePublish(payload)
			if err != nil {
				log.Printf("mqtt publish decode error: %v", err)
				continue
			}
			go m.handlePublish(topic, body)
		case 13: // PINGRESP
		case 9: // SUBACK
		default:
		}
	}
}

func (m *MinimalMQTTClient) handlePublish(topic string, body []byte) {
	for _, base := range m.topicBases() {
		requestTopic := base + "/request"
		if topic == requestTopic {
			m.handleRequestTopic(topic, body)
			return
		}
		prefix := base + "/call/"
		if strings.HasPrefix(topic, prefix) {
			m.handleLegacyCallTopic(topic, body, prefix)
			return
		}
	}
}

func (m *MinimalMQTTClient) handleRequestTopic(topic string, body []byte) {
	var env MQTTCallEnvelope
	dec := json.NewDecoder(bytes.NewReader(body))
	dec.UseNumber()
	if err := dec.Decode(&env); err != nil {
		resp := errResp("bad_json", err.Error(), map[string]any{"mqtt_topic": topic})
		m.publishJSON(m.Base+"/response", resp, "")
		return
	}
	if env.Payload == nil {
		env.Payload = map[string]any{}
	}
	if env.Context == nil {
		env.Context = map[string]any{}
	}
	resp := m.Server.Dispatch(context.Background(), CallRequest{URI: env.URI, Payload: env.Payload, Context: env.Context})
	replyTo := env.ReplyTo
	if replyTo == "" {
		replyTo = m.Base + "/response"
	}
	m.publishJSON(replyTo, resp, env.RequestID)
}

func (m *MinimalMQTTClient) handleLegacyCallTopic(topic string, body []byte, prefix string) {
	id := strings.Trim(strings.TrimPrefix(topic, prefix), "/")
	if id == "" || strings.Contains(id, "/") {
		id = "default"
	}
	var req CallRequest
	dec := json.NewDecoder(bytes.NewReader(body))
	dec.UseNumber()
	var resp CallResponse
	if err := dec.Decode(&req); err != nil {
		resp = errResp("bad_json", err.Error(), map[string]any{"mqtt_topic": topic})
	} else {
		resp = m.Server.Dispatch(context.Background(), req)
	}
	base := strings.TrimSuffix(prefix, "/call/")
	m.publishJSON(base+"/response/"+id, resp, id)
}

func (m *MinimalMQTTClient) publishJSON(topic string, resp CallResponse, requestID string) {
	b, _ := json.Marshal(resp)
	var out map[string]any
	_ = json.Unmarshal(b, &out)
	if requestID != "" {
		out["request_id"] = requestID
	}
	out["response_topic"] = topic
	b, _ = json.Marshal(out)
	if err := m.publish(topic, b); err != nil {
		log.Printf("mqtt publish response failed: %v", err)
	}
}

func mqttTCPAddr(raw string) (string, error) {
	u, err := url.Parse(raw)
	if err != nil || u.Scheme == "" {
		if strings.Contains(raw, ":") {
			return raw, nil
		}
		return raw + ":1883", nil
	}
	if u.Scheme != "tcp" && u.Scheme != "mqtt" {
		return "", fmt.Errorf("only tcp:// MQTT brokers are supported by uritic-host, got %s", u.Scheme)
	}
	if u.Port() == "" {
		return u.Host + ":1883", nil
	}
	return u.Host, nil
}

func (m *MinimalMQTTClient) connect() error {
	var payload bytes.Buffer
	writeMQTTString(&payload, m.ClientID)
	var vh bytes.Buffer
	writeMQTTString(&vh, "MQTT")
	vh.WriteByte(4)
	vh.WriteByte(0x02) // clean session
	_ = binary.Write(&vh, binary.BigEndian, uint16(30))
	pkt := append(vh.Bytes(), payload.Bytes()...)
	if err := writeMQTTPacket(m.conn, 0x10, pkt); err != nil {
		return err
	}
	pt, body, err := readMQTTPacket(m.conn)
	if err != nil {
		return err
	}
	if pt != 0x20 || len(body) < 2 || body[1] != 0 {
		return fmt.Errorf("MQTT CONNACK rejected: %x %x", pt, body)
	}
	return nil
}

func (m *MinimalMQTTClient) subscribe(topic string) error {
	var payload bytes.Buffer
	writeMQTTString(&payload, topic)
	payload.WriteByte(0) // qos0
	var vh bytes.Buffer
	_ = binary.Write(&vh, binary.BigEndian, uint16(1))
	pkt := append(vh.Bytes(), payload.Bytes()...)
	return writeMQTTPacket(m.conn, 0x82, pkt)
}

func (m *MinimalMQTTClient) publish(topic string, payload []byte) error {
	var body bytes.Buffer
	writeMQTTString(&body, topic)
	body.Write(payload)
	m.mu.Lock()
	defer m.mu.Unlock()
	return writeMQTTPacket(m.conn, 0x30, body.Bytes())
}

func (m *MinimalMQTTClient) pingLoop(ctx context.Context) {
	t := time.NewTicker(15 * time.Second)
	defer t.Stop()
	for {
		select {
		case <-ctx.Done():
			return
		case <-t.C:
			m.mu.Lock()
			_ = writeMQTTPacket(m.conn, 0xC0, nil)
			m.mu.Unlock()
		}
	}
}

func writeMQTTString(w io.Writer, s string) {
	_ = binary.Write(w, binary.BigEndian, uint16(len(s)))
	_, _ = io.WriteString(w, s)
}

func writeMQTTPacket(w io.Writer, packetType byte, payload []byte) error {
	if _, err := w.Write([]byte{packetType}); err != nil {
		return err
	}
	rem := len(payload)
	for {
		digit := byte(rem % 128)
		rem /= 128
		if rem > 0 {
			digit |= 0x80
		}
		if _, err := w.Write([]byte{digit}); err != nil {
			return err
		}
		if rem == 0 {
			break
		}
	}
	if len(payload) > 0 {
		_, err := w.Write(payload)
		return err
	}
	return nil
}

func readMQTTPacket(r io.Reader) (byte, []byte, error) {
	var hdr [1]byte
	if _, err := io.ReadFull(r, hdr[:]); err != nil {
		return 0, nil, err
	}
	mult, rem := 1, 0
	for i := 0; i < 4; i++ {
		var b [1]byte
		if _, err := io.ReadFull(r, b[:]); err != nil {
			return 0, nil, err
		}
		rem += int(b[0]&127) * mult
		if b[0]&128 == 0 {
			break
		}
		mult *= 128
	}
	payload := make([]byte, rem)
	if rem > 0 {
		_, err := io.ReadFull(r, payload)
		return hdr[0], payload, err
	}
	return hdr[0], payload, nil
}

func decodePublish(payload []byte) (string, []byte, error) {
	if len(payload) < 2 {
		return "", nil, io.ErrUnexpectedEOF
	}
	l := int(binary.BigEndian.Uint16(payload[:2]))
	if len(payload) < 2+l {
		return "", nil, io.ErrUnexpectedEOF
	}
	return string(payload[2 : 2+l]), payload[2+l:], nil
}

func parseStepperURI(raw string) (ParsedURI, error) {
	u, err := url.Parse(raw)
	if err != nil {
		return ParsedURI{}, err
	}
	if u.Scheme != "stepper" {
		return ParsedURI{}, fmt.Errorf("expected stepper:// URI, got %q", u.Scheme)
	}
	segments := strings.Split(strings.Trim(u.Path, "/"), "/")
	if len(segments) != 4 || segments[0] != "axis" {
		return ParsedURI{}, fmt.Errorf("expected /axis/{axis}/{query|command}/{action}, got %q", u.Path)
	}
	kind := segments[2]
	if kind != "query" && kind != "command" {
		return ParsedURI{}, fmt.Errorf("expected query or command, got %q", kind)
	}
	return ParsedURI{Device: u.Host, Axis: segments[1], Kind: kind, Action: segments[3]}, nil
}

var currentPositionRe = regexp.MustCompile(`(?im)^\s*Current position\s*:\s*(-?\d+)\s*$`)

func parseCurrentPosition(status string) int64 {
	m := currentPositionRe.FindStringSubmatch(status)
	if len(m) != 2 {
		return 0
	}
	v, _ := strconv.ParseInt(m[1], 10, 64)
	return v
}

func writeJSON(w http.ResponseWriter, status int, v any) {
	w.Header().Set("Access-Control-Allow-Origin", "*")
	w.Header().Set("Access-Control-Allow-Headers", "Content-Type, Authorization")
	w.Header().Set("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
	w.Header().Set("Content-Type", "application/json")
	w.WriteHeader(status)
	_ = json.NewEncoder(w).Encode(v)
}

func writeOptions(w http.ResponseWriter) {
	w.Header().Set("Access-Control-Allow-Origin", "*")
	w.Header().Set("Access-Control-Allow-Headers", "Content-Type, Authorization")
	w.Header().Set("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
	w.WriteHeader(http.StatusNoContent)
}

func errResp(code, msg string, details map[string]any) CallResponse {
	return CallResponse{OK: false, Error: &ErrorObject{Code: code, Message: msg, Details: details}}
}

func ticErr(op, code string, err error, stderr string, trace map[string]any) CallResponse {
	return CallResponse{OK: false, Operation: op, Error: &ErrorObject{Code: code, Message: err.Error(), Details: map[string]any{"stderr": strings.TrimSpace(stderr)}}, Trace: trace}
}

func boolFrom(m map[string]any, key string) bool {
	v, ok := m[key]
	if !ok || v == nil {
		return false
	}
	switch x := v.(type) {
	case bool:
		return x
	case string:
		b, _ := strconv.ParseBool(x)
		return b
	default:
		return false
	}
}

func strFrom(m map[string]any, key string) string {
	if v, ok := m[key]; ok && v != nil {
		return fmt.Sprint(v)
	}
	return ""
}
func stringValue(m map[string]any, key string, def string) string {
	if v, ok := m[key]; ok && v != nil {
		return fmt.Sprint(v)
	}
	return def
}

func intValue(m map[string]any, keys ...string) (int64, error) {
	for _, key := range keys {
		v, ok := m[key]
		if !ok || v == nil {
			continue
		}
		switch x := v.(type) {
		case json.Number:
			return x.Int64()
		case float64:
			return int64(x), nil
		case int:
			return int64(x), nil
		case int64:
			return x, nil
		case string:
			return strconv.ParseInt(x, 10, 64)
		}
	}
	return 0, fmt.Errorf("missing numeric key: %s", strings.Join(keys, ","))
}

func getenvDefault(k, def string) string {
	if v := os.Getenv(k); v != "" {
		return v
	}
	return def
}
func hostnameShort() string {
	h, _ := os.Hostname()
	if h == "" {
		return "local"
	}
	return strings.Split(h, ".")[0]
}
func abs64(v int64) int64 {
	if v < 0 {
		return -v
	}
	return v
}
func clamp64(v, lo, hi int64) int64 {
	if v < lo {
		return lo
	}
	if v > hi {
		return hi
	}
	return v
}

func corsMiddleware(next http.Handler) http.Handler {
	return http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Access-Control-Allow-Origin", "*")
		w.Header().Set("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
		w.Header().Set("Access-Control-Allow-Headers", "Content-Type, Authorization")
		next.ServeHTTP(w, r)
	})
}
