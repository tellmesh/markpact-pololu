#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
BIN="${BIN:-./dist/uritic-host-linux-amd64}"
WEB_DIR="${WEB_DIR:-./src/web}"
MQTT_BROKER="${MQTT_BROKER:-tcp://127.0.0.1:1883}"
MQTT_BASE="${MQTT_BASE:-tellmesh/tic-t249}"
exec "$BIN"   --listen "${LISTEN:-:8791}"   --web-dir "$WEB_DIR"   --mqtt-broker "$MQTT_BROKER"   --mqtt-base "$MQTT_BASE"
