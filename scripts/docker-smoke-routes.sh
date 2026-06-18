#!/usr/bin/env bash
set -euo pipefail
PORT="${URITIC_HTTP_PORT:-8791}"
curl -fsS "http://127.0.0.1:${PORT}/uri/routes" | python3 -m json.tool
