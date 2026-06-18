# UriPack: pololu-tic-t249-stepper

Cienki, procesowy kontrakt URI dla Pololu Tic T249. Kod źródłowy runtime znajduje się w `src/`.

Runtime może być różny:

- ESP32: HTTP/MQTT -> firmware -> I²C -> Tic T249.
- ESP32-P4: HTTP/MQTT -> firmware ESP-IDF -> native USB Host -> Tic T249.
- RPi3/Linux/Windows: HTTP/MQTT -> `uritic-host` -> `ticcmd` -> USB -> Tic T249.
- Docker PC: website + MQTT WebSocket + HTTP URI bridge -> `ticcmd` -> USB -> Tic T249.
- Web UI: statyczny HTML/JS -> HTTP lub MQTT over WebSocket.

```yaml markpact:pack
apiVersion: urisys.io/v1
kind: UriPack
metadata:
  id: pololu-tic-t249-stepper
  version: 0.3.0
  language: external

description: Platform-independent URI contract for Pololu Tic T249 stepper control.
schemes:
  - stepper

capabilities:
  - id: stepper-status
    uri: stepper://{device}/axis/{axis}/query/status
    kind: query
    operation: stepper.status
    handler: runtime://resolver/stepper.status
    side_effects: false
    approval: not_required

  - id: stepper-enable
    uri: stepper://{device}/axis/{axis}/command/enable
    kind: command
    operation: stepper.enable
    handler: runtime://resolver/stepper.enable
    side_effects: true
    approval: required

  - id: stepper-disable
    uri: stepper://{device}/axis/{axis}/command/disable
    kind: command
    operation: stepper.disable
    handler: runtime://resolver/stepper.disable
    side_effects: true
    approval: required

  - id: stepper-stop
    uri: stepper://{device}/axis/{axis}/command/stop
    kind: command
    operation: stepper.stop
    handler: runtime://resolver/stepper.stop
    side_effects: true
    approval: required

  - id: stepper-home
    uri: stepper://{device}/axis/{axis}/command/home
    kind: command
    operation: stepper.home
    handler: runtime://resolver/stepper.home
    side_effects: true
    approval: required

  - id: stepper-move-relative
    uri: stepper://{device}/axis/{axis}/command/move-relative
    kind: command
    operation: stepper.move_relative
    handler: runtime://resolver/stepper.move_relative
    side_effects: true
    approval: required

  - id: stepper-move-absolute
    uri: stepper://{device}/axis/{axis}/command/move-absolute
    kind: command
    operation: stepper.move_absolute
    handler: runtime://resolver/stepper.move_absolute
    side_effects: true
    approval: required

policy:
  default: deny_mutations_without_approval
  notes:
    - steps_are_tic_microsteps
    - command_calls_require_context_approved_true
    - dry_run_must_not_move_hardware

runtime:
  default_environment: mock
  source_root: src
  supports:
    - mock
    - esp32-i2c-http-mqtt
    - esp32p4-usb-http-mqtt
    - rpi3-linux-usb-http-mqtt-ticcmd
    - pc-linux-usb-http-mqtt-ticcmd
    - pc-windows-usb-http-mqtt-ticcmd
    - docker-pc-usb-http-mqtt-ws-ticcmd
  transports:
    - http
    - mqtt
  expose:
    - pack
    - service
    - flow
    - interface
    - adapter
```

```yaml markpact:run
scheme: stepper
default: flow
modes:
  - pack
  - service
  - flow
  - interface
  - adapter
service:
  port: 8791
  path: /uri/call
flow:
  ids:
    - tic-t249-smoke
    - tic-t249-safe-relative-move
    - tic-t249-hybrid-pc-esp32
uses:
  - uristepper
adapter:
  call: POST /uri/call
  mqtt_call_topic: tellmesh/tic-t249/call/{request_id}
  mqtt_response_topic: tellmesh/tic-t249/response/{request_id}
  mqtt_request_topic: tellmesh/tic-t249/request
  mqtt_legacy_base: uritic/tic-t249
  docker_compose: docker-compose.yml
  website: http://localhost:8080/
  routes: GET /uri/routes
  contract: GET /.well-known/markpact
  events: GET /events
```

```yaml markpact:flow id=tic-t249-smoke
flow:
  id: tic-t249-smoke
  description: Status + dry-run enable/disable smoke for every runtime.
defaults:
  approved: true
  dry_run: true
  environment: mock
do:
  - stepper://tic-t249/axis/x/query/status
  - stepper://tic-t249/axis/x/command/enable: {}
  - stepper://tic-t249/axis/x/command/disable: {}
```

```yaml markpact:flow id=tic-t249-safe-relative-move
flow:
  id: tic-t249-safe-relative-move
  description: Safe relative move using the same URI sequence on ESP32, ESP32-P4, RPi3, Windows and Linux.
defaults:
  approved: true
  dry_run: true
  environment: mock
do:
  - id: before
    uri: stepper://tic-t249/axis/x/query/status

  - id: enable
    uri: stepper://tic-t249/axis/x/command/enable
    payload: {}
    after: before

  - id: move
    uri: stepper://tic-t249/axis/x/command/move-relative
    payload:
      steps: 100
      speed_sps: 200
      accel_sps2: 100
    after: enable

  - id: after
    uri: stepper://tic-t249/axis/x/query/status
    after: move

  - id: stop
    uri: stepper://tic-t249/axis/x/command/stop
    payload: {}
    after: after
```

```yaml markpact:flow id=tic-t249-hybrid-pc-esp32
flow:
  id: tic-t249-hybrid-pc-esp32
  description: >
    Hybrid lab flow — status on PC and ESP32, move on PC authority.
    Requires profiles/urisys.runtime.hybrid.yaml (URISYS_RESOLVER_CONFIG).
defaults:
  approved: true
  dry_run: true
  environment: mock
do:
  - id: pc_before
    uri: stepper://tic-t249-pc/axis/x/query/status

  - id: esp32_before
    uri: stepper://tic-t249-esp32/axis/x/query/status
    after: pc_before

  - id: enable_pc
    uri: stepper://tic-t249-pc/axis/x/command/enable
    payload: {}
    after: esp32_before

  - id: move_pc
    uri: stepper://tic-t249-pc/axis/x/command/move-relative
    payload:
      steps: 100
      speed_sps: 200
      accel_sps2: 100
    after: enable_pc

  - id: pc_after
    uri: stepper://tic-t249-pc/axis/x/query/status
    after: move_pc

  - id: esp32_after
    uri: stepper://tic-t249-esp32/axis/x/query/status
    after: pc_after

  - id: stop_pc
    uri: stepper://tic-t249-pc/axis/x/command/stop
    payload: {}
    after: esp32_after
```

```yaml markpact:tests
tests:
  - id: stepper.status.mock
    uri: stepper://tic-t249/axis/x/query/status
    context:
      approved: false
      dry_run: true
      environment: mock
    payload: {}
    expect:
      ok: true
      operation: stepper.status

  - id: stepper.move_relative.requires_approval
    uri: stepper://tic-t249/axis/x/command/move-relative
    context:
      approved: false
      dry_run: true
      environment: mock
    payload:
      steps: 100
    expect:
      ok: false
      error:
        code: approval_required

  - id: stepper.move_relative.dry_run
    uri: stepper://tic-t249/axis/x/command/move-relative
    context:
      approved: true
      dry_run: true
      environment: mock
    payload:
      steps: 100
      speed_sps: 200
    expect:
      ok: true
      operation: stepper.move_relative
      result_contains:
        dry_run: true
        executed: false
```

```markdown markpact:docs
## Meaning

This is a URI/process contract, not a language-specific runtime contract.

Same call envelope:

    {
      "uri":"stepper://tic-t249/axis/x/command/move-relative",
      "payload":{"steps":100,"speed_sps":200},
      "context":{"approved":true,"dry_run":true,"environment":"mock"}
    }

Accepted by:

    ESP32 HTTP/MQTT firmware      -> I²C -> Tic T249
    ESP32-P4 HTTP/MQTT firmware   -> USB Host control transfers -> Tic T249
    RPi3 Go host bridge           -> ticcmd -> USB -> Tic T249
    Linux/Windows Go host bridge  -> ticcmd -> USB -> Tic T249
    Docker PC runtime             -> website + MQTT WS + HTTP bridge -> ticcmd -> USB -> Tic T249
    Web UI                        -> HTTP or MQTT-over-WebSocket -> runtime target

Docker Compose documents the URI surface with labels under `org.markpact.*` and mounts this Markpact under `/app/markpacts`. The running container also exposes:

    GET  /uri/routes
    GET  /uri/examples
    GET  /.well-known/markpact
    POST /uri/call

`steps` are Tic microsteps. The resolver decides where `stepper://tic-t249` is located.
```
