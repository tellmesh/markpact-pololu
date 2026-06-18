package main

import (
	"bytes"
	"context"
	"encoding/json"
	"errors"
	"flag"
	"fmt"
	"log"
	"net/http"
	"net/url"
	"os"
	"os/exec"
	"regexp"
	"strconv"
	"strings"
	"time"
)

type CallRequest struct {
	URI     string                 `json:"uri"`
	Payload map[string]any         `json:"payload"`
	Context map[string]any         `json:"context"`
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
	flag.Parse()

	s := &Server{Ticcmd: *ticcmd, Serial: *serial, MockOnly: *mock, MaxSteps: *maxSteps, CmdTimeout: 20 * time.Second}

	http.HandleFunc("/healthz", func(w http.ResponseWriter, r *http.Request) {
		writeJSON(w, http.StatusOK, map[string]any{"ok": true, "service": "uritic-host", "driver": "pololu-tic-t249", "transport": "usb-ticcmd"})
	})
	http.HandleFunc("/uri/call", s.handleCall)

	log.Printf("uritic-host listening on %s, ticcmd=%q, serial=%q, mock=%v", *listen, *ticcmd, *serial, *mock)
	log.Fatal(http.ListenAndServe(*listen, nil))
}

func (s *Server) handleCall(w http.ResponseWriter, r *http.Request) {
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
	if req.Payload == nil {
		req.Payload = map[string]any{}
	}
	if req.Context == nil {
		req.Context = map[string]any{}
	}

	resp := s.dispatch(r.Context(), req)
	status := http.StatusOK
	if !resp.OK && resp.Error != nil && resp.Error.Code == "bad_uri" {
		status = http.StatusBadRequest
	}
	writeJSON(w, status, resp)
}

func (s *Server) dispatch(ctx context.Context, req CallRequest) CallResponse {
	p, err := parseStepperURI(req.URI)
	if err != nil {
		return errResp("bad_uri", err.Error(), map[string]any{"uri": req.URI})
	}
	op := "stepper." + strings.ReplaceAll(p.Action, "-", "_")
	dryRun := boolFrom(req.Context, "dry_run") || strings.EqualFold(strFrom(req.Context, "environment"), "mock") || s.MockOnly
	approved := boolFrom(req.Context, "approved")

	trace := map[string]any{"device": p.Device, "axis": p.Axis, "kind": p.Kind, "action": p.Action, "dry_run": dryRun, "driver": "tic-t249"}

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
	w.Header().Set("Content-Type", "application/json")
	w.WriteHeader(status)
	_ = json.NewEncoder(w).Encode(v)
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
