#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ ! -f .env ]]; then
  cp .env.example .env
  echo "Created .env from .env.example; edit TIC_SERIAL if you have multiple Tic controllers."
fi
docker compose up -d --build
WEB_PORT="${URITIC_WEB_PORT:-8080}"
HTTP_PORT="${URITIC_HTTP_PORT:-8791}"
MQTT_PORT="${URITIC_MQTT_PORT:-1883}"
MQTT_WS_PORT="${URITIC_MQTT_WS_PORT:-9001}"
printf '\nWeb UI:      http://127.0.0.1:%s/\n' "$WEB_PORT"
printf 'HTTP URI:    http://127.0.0.1:%s/uri/call\n' "$HTTP_PORT"
printf 'MQTT TCP:    mqtt://127.0.0.1:%s\n' "$MQTT_PORT"
printf 'MQTT WS:     ws://127.0.0.1:%s/mqtt\n' "$MQTT_WS_PORT"
printf 'Routes:      http://127.0.0.1:%s/uri/routes\n' "$HTTP_PORT"
