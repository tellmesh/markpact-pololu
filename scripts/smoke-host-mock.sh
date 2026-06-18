#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="$ROOT/dist/uritic-host-linux-amd64"
if [[ ! -x "$BIN" ]]; then
  "$ROOT/scripts/build-host.sh"
fi
PORT="${PORT:-8791}"
"$BIN" --listen ":$PORT" --mock --web-dir "$ROOT/src/web" &
PID=$!
trap 'kill $PID 2>/dev/null || true' EXIT
sleep 0.5
curl -s "http://127.0.0.1:$PORT/uri/call"   -H 'Content-Type: application/json'   -d '{
    "uri":"stepper://tic-t249/axis/x/command/move-relative",
    "payload":{"steps":100,"speed_sps":200},
    "context":{"approved":true,"dry_run":true,"environment":"mock"}
  }'
echo
