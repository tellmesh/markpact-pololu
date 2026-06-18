# Docker PC runtime for Pololu Tic T249

This profile treats a PC Docker stack as another firmware/runtime target for the
same `stepper://` contract.

```text
browser HTML/JS
  -> HTTP website on :8080
  -> HTTP POST /uri/call on :8791
  -> MQTT over WebSocket on :9001/mqtt

uritic-pc container
  -> uritic-host
  -> ticcmd
  -> /dev/bus/usb
  -> Pololu Tic T249

mqtt container
  -> MQTT/TCP :1883 for runtimes
  -> MQTT/WebSocket :9001 for browser
```

## URI surface

The Docker stack exposes the URI contract in four places:

1. Dockerfile labels:

   ```text
   org.markpact.uri.scheme=stepper
   org.markpact.uri.http.call=POST /uri/call
   org.markpact.uri.mqtt.call=uritic/tic-t249/call/{request_id}
   org.markpact.uri.example={...}
   ```

2. Compose labels on `uritic-pc`, `web`, and `mqtt`.

3. Mounted Markpact files:

   ```text
   /app/markpacts/pololu-tic-t249.stepper.markpact.md
   /app/flows/tic-t249-safe-relative-move.uri.flow.yaml
   /app/profiles/targets.yaml
   ```

4. Runtime endpoints:

   ```text
   GET  /uri/routes
   GET  /uri/examples
   GET  /.well-known/markpact
   POST /uri/call
   ```

## Start

```bash
cp .env.example .env
./scripts/docker-up.sh
```

Open:

```text
http://127.0.0.1:8080/
```

The default panel request is:

```json
{
  "uri": "stepper://tic-t249/axis/x/command/move-relative",
  "payload": {"steps": 100, "speed_sps": 200},
  "context": {"approved": true, "dry_run": true, "environment": "mock"}
}
```

## HTTP smoke

```bash
./scripts/docker-smoke-http.sh
```

## MQTT smoke

```bash
./scripts/docker-smoke-mqtt.sh
```

MQTT topics:

```text
publish:   uritic/tic-t249/call/browser
subscribe: uritic/tic-t249/response/browser
```

The web browser uses MQTT over WebSocket:

```text
ws://127.0.0.1:9001/mqtt
```

The runtime container uses MQTT/TCP inside Compose:

```text
tcp://mqtt:1883
```

## USB access on native Linux Docker Engine

For the normal PC Linux path, Compose maps USB into the `uritic-pc` service:

```yaml
devices:
  - "${URITIC_USB_DEV:-/dev/bus/usb}:/dev/bus/usb"
device_cgroup_rules:
  - 'c 189:* rmw'
```

This is the simplest path for `ticcmd` because it uses the same USB stack as the
host. The container runs as root by default so it can open the mounted USB device
nodes. A hardened deployment can replace this with a narrower udev/group-based
mapping.

Useful diagnostics:

```bash
./scripts/docker-tic-list.sh
```

Expected checks inside the container:

```bash
lsusb
# look for Pololu vendor id 1ffb

ticcmd --list
# should print Tic serial/model when the USB connection is visible
```

## Docker Desktop / USB-IP note

Docker Desktop does not behave like native Linux Docker Engine for physical USB
passthrough. Use `docker-compose.usbip.yml` as a documented helper template only,
or keep the USB runtime on the host/RPi/ESP32 and let Docker host only the web and
MQTT layers.

Example template start:

```bash
docker compose -f docker-compose.yml -f docker-compose.usbip.yml --profile usbip up -d usbip-keeper
```

Then attach the Tic device in the Docker Desktop VM using the USB/IP commands
shown by the helper. Keep the helper running while the device is attached.

## Real motion safety

A command moves hardware only when all are true:

```text
context.approved == true
context.dry_run == false
context.environment == "real"
```

Dry-run calls validate and plan the `ticcmd` command but do not execute it.

## Real call example

```bash
curl -fsS http://127.0.0.1:8791/uri/call \
  -H 'Content-Type: application/json' \
  -d '{
    "uri": "stepper://tic-t249/axis/x/command/move-relative",
    "payload": {"steps": 100, "speed_sps": 200},
    "context": {"approved": true, "dry_run": false, "environment": "real"}
  }'
```
