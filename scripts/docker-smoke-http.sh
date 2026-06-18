#!/usr/bin/env bash
set -euo pipefail
PORT="${URITIC_HTTP_PORT:-8791}"
curl -fsS "http://127.0.0.1:${PORT}/uri/call" \
  -H 'Content-Type: application/json' \
  -d '{
    "uri": "stepper://tic-t249/axis/x/command/move-relative",
    "payload": {"steps": 100, "speed_sps": 200},
    "context": {"approved": true, "dry_run": true, "environment": "mock"}
  }' | python3 -m json.tool
