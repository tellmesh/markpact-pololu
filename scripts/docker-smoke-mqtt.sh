#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
BASE="${URITIC_MQTT_BASE:-tellmesh/tic-t249}"
REQ_ID="smoke"
BODY='{"uri":"stepper://tic-t249/axis/x/command/move-relative","payload":{"steps":100,"speed_sps":200},"context":{"approved":true,"dry_run":true,"environment":"mock"}}'

docker compose exec -T mqtt sh -lc "mosquitto_sub -h mqtt -p 1883 -t '${BASE}/response/${REQ_ID}' -C 1 -W 8" > /tmp/uritic-mqtt-response.json &
SUB_PID=$!
sleep 1
docker compose exec -T mqtt mosquitto_pub -h mqtt -p 1883 -t "${BASE}/call/${REQ_ID}" -m "$BODY"
wait "$SUB_PID"
python3 -m json.tool /tmp/uritic-mqtt-response.json
