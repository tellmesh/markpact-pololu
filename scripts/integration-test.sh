#!/usr/bin/env bash
# End-to-end integration test for markpact-pololu (mock mode, no USB hardware).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

PORT="${PORT:-8791}"
MQTT_PORT="${MQTT_PORT:-11883}"
BIN="$ROOT/dist/uritic-host-linux-amd64"
HOST_PID=""
MQTT_CID=""

cleanup() {
  [[ -n "$HOST_PID" ]] && kill "$HOST_PID" 2>/dev/null || true
  [[ -n "$MQTT_CID" ]] && docker rm -f "$MQTT_CID" >/dev/null 2>&1 || true
}
trap cleanup EXIT

pass() { echo "PASS: $*"; }
fail() { echo "FAIL: $*" >&2; exit 1; }

json_ok() {
  python3 -c "import json,sys; d=json.load(sys.stdin); sys.exit(0 if d.get('ok') else 1)"
}

echo "== build uritic-host =="
(cd src/host && go build -o "$BIN" ./cmd/uritic-host/)

echo "== start mosquitto =="
MQTT_CID="uritic-test-mqtt-$$"
docker rm -f "$MQTT_CID" >/dev/null 2>&1 || true
docker run -d --name "$MQTT_CID" -p "${MQTT_PORT}:1883" eclipse-mosquitto:2 \
  sh -c 'echo "listener 1883" > /mosquitto/config/mosquitto.conf && echo "allow_anonymous true" >> /mosquitto/config/mosquitto.conf && mosquitto -c /mosquitto/config/mosquitto.conf'
sleep 1

echo "== start uritic-host (mock + mqtt) =="
"$BIN" \
  --listen ":$PORT" \
  --mock \
  --web-dir "$ROOT/src/web" \
  --mqtt-broker "tcp://127.0.0.1:$MQTT_PORT" \
  --mqtt-base "tellmesh/tic-t249" \
  --mqtt-legacy-base "uritic/tic-t249" &
HOST_PID=$!
sleep 0.8

echo "== HTTP health =="
curl -fsS "http://127.0.0.1:$PORT/healthz" | json_ok && pass "healthz"

echo "== HTTP routes =="
curl -fsS "http://127.0.0.1:$PORT/uri/routes" | python3 -c "
import json,sys
d=json.load(sys.stdin)
assert d.get('ok'), d
assert d.get('mqtt',{}).get('base')=='tellmesh/tic-t249', d.get('mqtt')
" && pass "routes + mqtt base"

echo "== HTTP status query =="
curl -fsS "http://127.0.0.1:$PORT/uri/call" -H 'Content-Type: application/json' \
  -d '{"uri":"stepper://tic-t249/axis/x/query/status","payload":{},"context":{"dry_run":true}}' \
  | python3 -c "
import json,sys
d=json.load(sys.stdin)
assert d.get('ok') and d.get('operation')=='stepper.status', d
" && pass "http status"

echo "== HTTP move dry-run + trace_id =="
curl -fsS "http://127.0.0.1:$PORT/uri/call" -H 'Content-Type: application/json' \
  -d '{"uri":"stepper://tic-t249/axis/x/command/move-relative","payload":{"steps":50,"speed_sps":200},"context":{"approved":true,"dry_run":true},"trace_id":"test-trace-01","request_id":"req-http-1"}' \
  | python3 -c "
import json,sys
d=json.load(sys.stdin)
assert d.get('ok'), d
assert d.get('result',{}).get('dry_run') is True, d
assert d.get('trace',{}).get('trace_id')=='test-trace-01', d.get('trace')
" && pass "http move dry-run trace"

echo "== HTTP approval required =="
curl -fsS "http://127.0.0.1:$PORT/uri/call" -H 'Content-Type: application/json' \
  -d '{"uri":"stepper://tic-t249/axis/x/command/enable","payload":{},"context":{"approved":false,"dry_run":true}}' \
  | python3 -c "
import json,sys
d=json.load(sys.stdin)
assert not d.get('ok') and d.get('error',{}).get('code')=='approval_required', d
" && pass "http approval gate"

mqtt_roundtrip() {
  local base="$1"
  local req_id="$2"
  local body='{"uri":"stepper://tic-t249/axis/x/query/status","payload":{},"context":{"approved":true,"dry_run":true}}'
  python3 - "$MQTT_CID" "$base" "$req_id" "$body" <<'PY'
import json, subprocess, sys, time
cid, base, req_id, body = sys.argv[1:5]
sub_topic = f"{base}/response/{req_id}"
pub_topic = f"{base}/call/{req_id}"
proc = subprocess.Popen(
    ["docker", "exec", "-i", cid, "mosquitto_sub", "-h", "127.0.0.1", "-p", "1883", "-t", sub_topic, "-C", "1", "-W", "5"],
    stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
)
time.sleep(0.3)
subprocess.run(
    ["docker", "exec", "-i", cid, "mosquitto_pub", "-h", "127.0.0.1", "-p", "1883", "-t", pub_topic, "-m", body],
    check=True,
)
out, err = proc.communicate(timeout=8)
if proc.returncode != 0:
    raise SystemExit(f"sub failed rc={proc.returncode} err={err!r} out={out!r}")
d = json.loads(out)
assert d.get("ok") and d.get("operation") == "stepper.status", d
print(json.dumps(d))
PY
}

echo "== MQTT tellmesh legacy call topic =="
mqtt_roundtrip "tellmesh/tic-t249" "smoke-tellmesh" >/tmp/uritic-mqtt-tellmesh.json && pass "mqtt tellmesh"

echo "== MQTT uritic legacy call topic =="
mqtt_roundtrip "uritic/tic-t249" "smoke-legacy" >/tmp/uritic-mqtt-legacy.json && pass "mqtt legacy uritic"

echo "== MQTT modern request/reply =="
python3 - "$MQTT_CID" <<'PY'
import json, subprocess, sys, time
cid = sys.argv[1]
body = json.dumps({
    "request_id": "modern-1",
    "reply_to": "tellmesh/tic-t249/response/modern-1",
    "uri": "stepper://tic-t249/axis/x/command/stop",
    "payload": {},
    "context": {"approved": True, "dry_run": True},
})
proc = subprocess.Popen(
    ["docker", "exec", "-i", cid, "mosquitto_sub", "-h", "127.0.0.1", "-p", "1883", "-t", "tellmesh/tic-t249/response/modern-1", "-C", "1", "-W", "5"],
    stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
)
time.sleep(0.3)
subprocess.run(
    ["docker", "exec", "-i", cid, "mosquitto_pub", "-h", "127.0.0.1", "-p", "1883", "-t", "tellmesh/tic-t249/request", "-m", body],
    check=True,
)
out, err = proc.communicate(timeout=8)
if proc.returncode != 0:
    raise SystemExit(f"modern mqtt failed: {err!r} {out!r}")
d = json.loads(out)
assert d.get("ok"), d
PY
pass "mqtt modern request/reply"

if command -v urisys >/dev/null; then
  echo "== urisys flow (dry-run delegate plan) =="
  export TELLMESH_ROOT="${TELLMESH_ROOT:-$HOME/github/tellmesh}"
  cat > /tmp/urisys-test-resolver.yaml <<YAML
environment: test
targets:
  tic-t249:
    platform: pc-linux
    transport: http
    endpoint: http://127.0.0.1:$PORT/uri/call
    adapter: external
YAML
  export URISYS_RESOLVER_CONFIG=/tmp/urisys-test-resolver.yaml
  urisys markpact run "$ROOT/markpacts/pololu-tic-t249.stepper.markpact.md#tic-t249-smoke" \
    --approve --dry-run --force >/tmp/urisys-flow.json
  python3 -c "
import json
d=json.load(open('/tmp/urisys-flow.json'))
assert d.get('ok'), d
flows=d.get('flows') or []
assert flows and flows[0].get('ok'), flows
assert all(r.get('transport')=='http' for r in flows[0].get('results',[])), flows
"
  pass "urisys flow http delegate (dry-run plan)"

  echo "== uricore HTTP delegate (live call to mock host) =="
  cat > /tmp/urisys-http-live-resolver.yaml <<YAML
environment: test
targets:
  tic-t249:
    transport: http
    endpoint: http://127.0.0.1:$PORT/uri/call
YAML
  PYTHONPATH="${TELLMESH_ROOT}/uriresolver/src:${TELLMESH_ROOT}/uricore/core/python:${PYTHONPATH:-}" python3 - <<'PY'
import json
from uri_control.edge.runtime import Runtime
from uri_control.resolver import load_resolver_into_runtime

rt = Runtime(config={})
load_resolver_into_runtime(rt, "/tmp/urisys-http-live-resolver.yaml")
rt.register(
    "stepper://tic-t249/axis/{axis}/query/status",
    "runtime://resolver/stepper.status",
    kind="query",
    operation="stepper.status",
)
res = rt.call("stepper://tic-t249/axis/x/query/status", {}, {"approved": True, "dry_run": False, "environment": "real"})
assert res.get("delegated") and res.get("transport") == "http", res
assert res.get("ok") and res.get("operation") == "stepper.status", res
assert res.get("result", {}).get("device") == "tic-t249", res
print(json.dumps({"ok": True}))
PY
  pass "uricore http live delegate"
else
  echo "SKIP: urisys not in PATH"
fi

if python3 -c "import paho.mqtt.client" 2>/dev/null; then
  echo "== uricore MQTT native delegate =="
  cat > /tmp/urisys-mqtt-resolver.yaml <<YAML
environment: test
targets:
  tic-t249:
    platform: pc-linux
    transport: mqtt
    endpoint: tellmesh/tic-t249/call/{request_id}
    options:
      broker: tcp://127.0.0.1:$MQTT_PORT
      timeout_ms: 8000
YAML
  PYTHONPATH="${TELLMESH_ROOT:-$HOME/github/tellmesh}/uriresolver/src:${TELLMESH_ROOT:-$HOME/github/tellmesh}/uricore/core/python:${PYTHONPATH:-}" python3 - <<'PY'
import json, os
from uri_control.edge.runtime import Runtime
from uri_control.resolver import load_resolver_into_runtime

rt = Runtime(config={})
load_resolver_into_runtime(rt, "/tmp/urisys-mqtt-resolver.yaml")
rt.register(
    "stepper://tic-t249/axis/{axis}/query/status",
    "runtime://resolver/stepper.status",
    kind="query",
    operation="stepper.status",
)
res = rt.call(
    "stepper://tic-t249/axis/x/query/status",
    {},
    {"approved": True, "dry_run": False, "environment": "real"},
)
assert res.get("delegated") and res.get("transport") == "mqtt", res
assert res.get("ok"), res
print(json.dumps({"ok": True, "transport": res.get("transport")}))
PY
  pass "uricore mqtt native delegate"
else
  echo "SKIP: paho-mqtt not installed for native mqtt delegate test"
fi

echo ""
echo "ALL INTEGRATION TESTS PASSED"
