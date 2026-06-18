# Markpact Pololu Tic T249 Stepper Runtime Example

Markpact Pololu Tic T249 Stepper Runtime Example

## Contents

- [Metadata](#metadata)
- [Architecture](#architecture)
- [Interfaces](#interfaces)
- [Workflows](#workflows)
- [Configuration](#configuration)
- [Deployment](#deployment)
- [Environment Variables (`.env.example`)](#environment-variables-envexample)
- [Makefile Targets](#makefile-targets)
- [Code Analysis](#code-analysis)
- [Call Graph](#call-graph)
- [Test Contracts](#test-contracts)
- [Intent](#intent)

## Metadata

- **name**: `markpact-pololu`
- **version**: `0.0.0`
- **ecosystem**: SUMD + DOQL + testql + taskfile
- **generated_from**: Makefile, testql(1), app.doql.less, .env.example, docker-compose.yml, project/(3 analysis files)

## Architecture

```
SUMD (description) → DOQL/source (code) → taskfile (automation) → testql (verification)
```

### DOQL Application Declaration (`app.doql.less`)

```less markpact:doql path=app.doql.less
// LESS format — define @variables here as needed

app {
  name: markpact-pololu;
  version: 0.1.0;
}

integration[name="mqtt"] {
  type: mqtt;
}

workflow[name="host"] {
  trigger: manual;
  step-1: run cmd=./scripts/build-host.sh;
}

workflow[name="esp32"] {
  trigger: manual;
  step-1: run cmd=./scripts/build-esp32.sh;
}

workflow[name="esp32p4"] {
  trigger: manual;
  step-1: run cmd=./scripts/build-esp32p4-usb.sh;
}

workflow[name="smoke"] {
  trigger: manual;
  step-1: run cmd=./scripts/smoke-host-mock.sh;
}

workflow[name="resolver"] {
  trigger: manual;
  step-1: run cmd=python3 scripts/generate-urisys-runtime.py;
}

workflow[name="resolver-check"] {
  trigger: manual;
  step-1: run cmd=python3 scripts/generate-urisys-runtime.py --check;
}

workflow[name="ci"] {
  trigger: manual;
  step-1: run cmd=./scripts/ci-markpact.sh;
}

workflow[name="integration-test"] {
  trigger: manual;
  step-1: run cmd=./scripts/integration-test.sh;
}

workflow[name="clean"] {
  trigger: manual;
  step-1: run cmd=rm -rf dist/* src/firmware/esp32-i2c-http-mqtt/.pio src/firmware/esp32p4-usb-http-mqtt/build;
}

workflow[name="package"] {
  trigger: manual;
  step-1: run cmd=./scripts/build-host.sh;
  step-2: run cmd=zip -r markpact-pololu-tic-t249-src.zip README.md Makefile markpacts flows profiles mqtt scripts docs src dist;
}

env_vars {
  keys: URITIC_IMAGE_TAG, URITIC_HTTP_PORT, URITIC_WEB_PORT, URITIC_MQTT_PORT, URITIC_MQTT_WS_PORT, URITIC_MQTT_BASE, URITIC_MQTT_LEGACY_BASE, URITIC_MQTT_CLIENT_ID, TIC_SERIAL, URITIC_USB_DEV, POLOLU_TIC_URL, USBIP_BUSID;
}

deploy {
  target: docker-compose;
  compose_file: docker-compose.yml;
}

environment[name="local"] {
  runtime: docker-compose;
  env_file: .env;
  template_file: .env.example;
  vars: POLOLU_TIC_URL, TIC_SERIAL, URITIC_HTTP_PORT, URITIC_IMAGE_TAG, URITIC_MQTT_BASE, URITIC_MQTT_CLIENT_ID, URITIC_MQTT_LEGACY_BASE, URITIC_MQTT_PORT, URITIC_MQTT_WS_PORT, URITIC_USB_DEV, URITIC_WEB_PORT, USBIP_BUSID;
}
```

## Interfaces

### testql Scenarios

#### `testql-scenarios/generated-api-smoke.testql.toon.yaml`

```toon markpact:testql path=testql-scenarios/generated-api-smoke.testql.toon.yaml
# SCENARIO: Auto-generated API Smoke Tests
# TYPE: api
# GENERATED: true
# DETECTORS: ConfigEndpointDetector

CONFIG[5]{key, value}:
  base_url, http://localhost:8101
  timeout_ms, 10000
  retry_count, 3
  retry_backoff_ms, 1000
  detected_frameworks, ConfigEndpointDetector

# Wait for service to be ready
WAIT 1000

# Health check
API GET /api/health 200
ASSERT_STATUS 200

# REST API Endpoints (1 unique)
API[1]{method, endpoint, expected_status}:
  GET, /, 200

# Capture useful values from responses for subsequent tests
# CAPTURE request_id FROM 'headers.x-request-id'
# CAPTURE session_token FROM 'body.token'

ASSERT[2]{field, operator, expected}:
  _status, <, 500
  _status, >=, 200

# Conditional flow for error handling
FLOW[2]{condition, action}:
  _status >= 500, LOG 'Server error detected'
  _status == 429, WAIT 2000  # Rate limit - wait and retry


# Summary by Framework:
#   env: 2 endpoints
```

## Workflows

## Configuration

```yaml
project:
  name: markpact-pololu
  version: 0.0.0
  env: local
```

## Deployment

```bash markpact:run
pip install markpact-pololu

# development install
pip install -e .[dev]
```

### Docker Compose (`docker-compose.yml`)

- **uritic-pc** image=`markpact/uritic-pc:${URITIC_IMAGE_TAG:-0.1.0}` ports: `${URITIC_HTTP_PORT:-8791}:8791`
- **web** image=`nginx:1.27-alpine` ports: `${URITIC_WEB_PORT:-8080}:80`
- **mqtt** image=`eclipse-mosquitto:2` ports: `${URITIC_MQTT_PORT:-1883}:1883`, `${URITIC_MQTT_WS_PORT:-9001}:9001`

## Environment Variables (`.env.example`)

| Variable | Default | Description |
|----------|---------|-------------|
| `URITIC_IMAGE_TAG` | `0.1.0` | Docker PC runtime profile |
| `URITIC_HTTP_PORT` | `8791` |  |
| `URITIC_WEB_PORT` | `8080` |  |
| `URITIC_MQTT_PORT` | `1883` |  |
| `URITIC_MQTT_WS_PORT` | `9001` |  |
| `URITIC_MQTT_BASE` | `tellmesh/tic-t249` |  |
| `URITIC_MQTT_LEGACY_BASE` | `uritic/tic-t249` |  |
| `URITIC_MQTT_CLIENT_ID` | `uritic-docker-pc` |  |
| `TIC_SERIAL` | `*(not set)*` | Optional Pololu Tic serial number when multiple controllers are attached. |
| `URITIC_USB_DEV` | `/dev/bus/usb` | device node, but /dev/bus/usb is the most reliable for libusb/ticcmd. |
| `POLOLU_TIC_URL` | `https://www.pololu.com/file/0J1348/pololu-tic-1.8.1-linux-x86.tar.xz` | POLOLU_TIC_URL=https://www.pololu.com/file/0J1349/pololu-tic-1.8.1-linux-rpi.tar.xz |
| `USBIP_BUSID` | `*(not set)*` | Docker Desktop USB/IP optional profile. |

## Makefile Targets

- `host`
- `esp32`
- `esp32p4`
- `all`
- `smoke`
- `resolver`
- `resolver-check`
- `ci`
- `integration-test`
- `clean`
- `package`

## Code Analysis

### `project/map.toon.yaml`

```toon markpact:analysis path=project/map.toon.yaml
# markpact-pololu | 27f 2288L | shell:20,go:2,javascript:2,less:1,python:1,css:1 | 2026-06-18
# stats: 7 func | 0 cls | 27 mod | CC̄=6.9 | critical:1 | cycles:0
# alerts[5]: CC profile_transport=21; CC build_resolver=9; CC main=6; CC runtime_profiles=4; CC load_targets=3
# hotspots[5]: main fan=12; build_resolver fan=10; profile_transport fan=5; load_targets fan=4; runtime_profiles fan=4
# evolution: baseline
# Keys: M=modules, D=details, i=imports, e=exports, c=classes, f=functions, m=methods
M[27]:
  app.doql.less,78
  host/cmd/uritic-host/main.go,360
  project.sh,63
  scripts/build-all.sh,15
  scripts/build-esp32.sh,27
  scripts/build-esp32p4-usb.sh,16
  scripts/build-host.sh,32
  scripts/ci-markpact.sh,25
  scripts/docker-build.sh,5
  scripts/docker-down.sh,5
  scripts/docker-smoke-http.sh,11
  scripts/docker-smoke-mqtt.sh,14
  scripts/docker-smoke-routes.sh,5
  scripts/docker-tic-list.sh,5
  scripts/docker-up.sh,18
  scripts/flash-esp32.sh,6
  scripts/generate-urisys-runtime.py,206
  scripts/integration-test.sh,248
  scripts/run-linux-http-mqtt.sh,9
  scripts/run-rpi3-http-mqtt.sh,9
  scripts/run-urisys-flow.sh,38
  scripts/smoke-host-mock.sh,19
  src/host/cmd/uritic-host/main.go,881
  src/web/app.js,86
  src/web/mqtt-ws-mini.js,86
  src/web/styles.css,19
  tree.sh,2
D:
  scripts/generate-urisys-runtime.py:
    e: load_targets,mqtt_meta,profile_transport,runtime_profiles,build_resolver,render_header,main
    load_targets(path)
    mqtt_meta(data)
    profile_transport(profile;profile_name)
    runtime_profiles(profiles;mqtt)
    build_resolver(data;spec)
    render_header(spec)
    main()
```

### `project/logic.pl`

```prolog markpact:analysis path=project/logic.pl
% ── Project Metadata ─────────────────────────────────────
project_metadata('markpact-pololu', '0.0.0', 'python').

% ── Project Files ────────────────────────────────────────
project_file('app.doql.less', 78, 'less').
project_file('host/cmd/uritic-host/main.go', 360, 'go').
project_file('project.sh', 63, 'shell').
project_file('scripts/build-all.sh', 15, 'shell').
project_file('scripts/build-esp32.sh', 27, 'shell').
project_file('scripts/build-esp32p4-usb.sh', 16, 'shell').
project_file('scripts/build-host.sh', 32, 'shell').
project_file('scripts/ci-markpact.sh', 25, 'shell').
project_file('scripts/docker-build.sh', 5, 'shell').
project_file('scripts/docker-down.sh', 5, 'shell').
project_file('scripts/docker-smoke-http.sh', 11, 'shell').
project_file('scripts/docker-smoke-mqtt.sh', 14, 'shell').
project_file('scripts/docker-smoke-routes.sh', 5, 'shell').
project_file('scripts/docker-tic-list.sh', 5, 'shell').
project_file('scripts/docker-up.sh', 18, 'shell').
project_file('scripts/flash-esp32.sh', 6, 'shell').
project_file('scripts/generate-urisys-runtime.py', 206, 'python').
project_file('scripts/integration-test.sh', 248, 'shell').
project_file('scripts/run-linux-http-mqtt.sh', 9, 'shell').
project_file('scripts/run-rpi3-http-mqtt.sh', 9, 'shell').
project_file('scripts/run-urisys-flow.sh', 38, 'shell').
project_file('scripts/smoke-host-mock.sh', 19, 'shell').
project_file('src/host/cmd/uritic-host/main.go', 881, 'go').
project_file('src/web/app.js', 86, 'javascript').
project_file('src/web/mqtt-ws-mini.js', 86, 'javascript').
project_file('src/web/styles.css', 19, 'css').
project_file('tree.sh', 2, 'shell').

% ── Python Functions ─────────────────────────────────────
python_function('scripts/generate-urisys-runtime.py', 'load_targets', 1, 3, 4).
python_function('scripts/generate-urisys-runtime.py', 'mqtt_meta', 1, 3, 3).
python_function('scripts/generate-urisys-runtime.py', 'profile_transport', 2, 21, 5).
python_function('scripts/generate-urisys-runtime.py', 'runtime_profiles', 2, 4, 4).
python_function('scripts/generate-urisys-runtime.py', 'build_resolver', 2, 9, 10).
python_function('scripts/generate-urisys-runtime.py', 'render_header', 1, 2, 1).
python_function('scripts/generate-urisys-runtime.py', 'main', 0, 6, 12).

% ── Python Classes ───────────────────────────────────────

% ── Dependencies ─────────────────────────────────────────

% ── Makefile Targets ─────────────────────────────────────
makefile_target('host', '').
makefile_target('esp32', '').
makefile_target('esp32p4', '').
makefile_target('all', '').
makefile_target('smoke', '').
makefile_target('resolver', '').
makefile_target('resolver-check', '').
makefile_target('ci', '').
makefile_target('integration-test', '').
makefile_target('clean', '').
makefile_target('package', '').

% ── Taskfile Tasks ───────────────────────────────────────

% ── Environment Variables ────────────────────────────────
env_variable('URITIC_IMAGE_TAG', '0.1.0', 'Docker PC runtime profile').
env_variable('URITIC_HTTP_PORT', '8791', '').
env_variable('URITIC_WEB_PORT', '8080', '').
env_variable('URITIC_MQTT_PORT', '1883', '').
env_variable('URITIC_MQTT_WS_PORT', '9001', '').
env_variable('URITIC_MQTT_BASE', 'tellmesh/tic-t249', '').
env_variable('URITIC_MQTT_LEGACY_BASE', 'uritic/tic-t249', '').
env_variable('URITIC_MQTT_CLIENT_ID', 'uritic-docker-pc', '').
env_variable('TIC_SERIAL', '*(not set)*', 'Optional Pololu Tic serial number when multiple controllers are attached.').
env_variable('URITIC_USB_DEV', '/dev/bus/usb', 'device node, but /dev/bus/usb is the most reliable for libusb/ticcmd.').
env_variable('POLOLU_TIC_URL', 'https://www.pololu.com/file/0J1348/pololu-tic-1.8.1-linux-x86.tar.xz', 'POLOLU_TIC_URL=https://www.pololu.com/file/0J1349/pololu-tic-1.8.1-linux-rpi.tar.xz').
env_variable('USBIP_BUSID', '*(not set)*', 'Docker Desktop USB/IP optional profile.').

% ── TestQL Scenarios ─────────────────────────────────────
testql_scenario('generated-api-smoke.testql.toon.yaml', 'api').

% ── Semantic Facts from SUMD.md ──────────────────────────
```

## Call Graph

*191 nodes · 232 edges · 9 modules · CC̄=3.5*

### Hubs (by degree)

| Function | CC | in | out | total |
|----------|----|----|-----|-------|
| `handleUriCall` *(in esp32.src.main)* | 37 ⚠ | 0 | 33 | **33** |
| `handleUriCallJson` *(in src.firmware.esp32-i2c-http-mqtt.src.main)* | 36 ⚠ | 2 | 25 | **27** |
| `main` *(in src.host.cmd.uritic-host.main)* | 9 | 0 | 25 | **25** |
| `profile_transport` *(in scripts.generate-urisys-runtime)* | 21 ⚠ | 2 | 23 | **25** |
| `Dispatch` *(in src.host.cmd.uritic-host.main)* | 32 ⚠ | 3 | 20 | **23** |
| `connect` *(in src.web.mqtt-ws-mini.MiniMqttWs)* | 7 | 0 | 19 | **19** |
| `dispatch` *(in host.cmd.uritic-host.main)* | 26 ⚠ | 1 | 18 | **19** |
| `control` *(in src.firmware.esp32p4-usb-http-mqtt.main.tic_usb)* | 15 ⚠ | 7 | 11 | **18** |

```toon markpact:analysis path=project/calls.toon.yaml
# code2llm call graph | /home/tom/github/tellmesh/markpact-pololu
# generated in 0.13s
# nodes: 191 | edges: 232 | modules: 9
# CC̄=3.5

HUBS[20]:
  esp32.src.main.handleUriCall
    CC=37  in:0  out:33  total:33
  src.firmware.esp32-i2c-http-mqtt.src.main.handleUriCallJson
    CC=36  in:2  out:25  total:27
  src.host.cmd.uritic-host.main.main
    CC=9  in:0  out:25  total:25
  scripts.generate-urisys-runtime.profile_transport
    CC=21  in:2  out:23  total:25
  src.host.cmd.uritic-host.main.Dispatch
    CC=32  in:3  out:20  total:23
  src.web.mqtt-ws-mini.MiniMqttWs.connect
    CC=7  in:0  out:19  total:19
  host.cmd.uritic-host.main.dispatch
    CC=26  in:1  out:18  total:19
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.control
    CC=15  in:7  out:11  total:18
  src.firmware.esp32p4-usb-http-mqtt.main.main.add_trace
    CC=29  in:1  out:17  total:18
  scripts.generate-urisys-runtime.build_resolver
    CC=9  in:1  out:15  total:16
  scripts.generate-urisys-runtime.main
    CC=6  in:0  out:15  total:15
  src.host.cmd.uritic-host.main.handleLegacyCallTopic
    CC=4  in:1  out:14  total:15
  src.host.cmd.uritic-host.main.run
    CC=17  in:1  out:12  total:13
  host.cmd.uritic-host.main.main
    CC=2  in:0  out:12  total:12
  src.firmware.esp32p4-usb-http-mqtt.main.main.app_main
    CC=2  in:2  out:10  total:12
  host.cmd.uritic-host.main.runTiccmd
    CC=5  in:2  out:10  total:12
  src.host.cmd.uritic-host.main.connect
    CC=6  in:1  out:11  total:12
  src.host.cmd.uritic-host.main.handleCall
    CC=8  in:0  out:12  total:12
  src.host.cmd.uritic-host.main.runTiccmd
    CC=5  in:2  out:10  total:12
  src.host.cmd.uritic-host.main.handleRequestTopic
    CC=5  in:1  out:10  total:11

MODULES:
  esp32.src.main  [16 funcs]
    addTrace  CC=4  out:9
    delay  CC=1  out:0
    handleUriCall  CC=37  out:33
    in  CC=2  out:2
    jsonBool  CC=6  out:2
    jsonString  CC=2  out:2
    loop  CC=1  out:2
    out  CC=4  out:9
    parseStepperUri  CC=8  out:4
    sendError  CC=1  out:1
  host.cmd.uritic-host.main  [15 funcs]
    boolFrom  CC=6  out:1
    clamp64  CC=3  out:0
    dispatch  CC=26  out:18
    errResp  CC=1  out:0
    getenvDefault  CC=2  out:1
    handleCall  CC=9  out:10
    intValue  CC=10  out:5
    main  CC=2  out:12
    moveArgs  CC=5  out:5
    parseStepperURI  CC=7  out:5
  scripts.generate-urisys-runtime  [6 funcs]
    build_resolver  CC=9  out:15
    load_targets  CC=3  out:4
    main  CC=6  out:15
    mqtt_meta  CC=3  out:3
    profile_transport  CC=21  out:23
    runtime_profiles  CC=4  out:5
  src.firmware.esp32-i2c-http-mqtt.src.main  [23 funcs]
    F  CC=1  out:1
    addError  CC=1  out:1
    applyMotionLimits  CC=5  out:3
    base  CC=1  out:1
    clamp32  CC=3  out:0
    delay  CC=1  out:3
    ensureMqtt  CC=1  out:0
    handleHttpCall  CC=3  out:5
    handleUriCallJson  CC=36  out:25
    htmlPage  CC=1  out:1
  src.firmware.esp32p4-usb-http-mqtt.main.main  [32 funcs]
    ESP_ERROR_CHECK  CC=1  out:0
    ESP_LOGI  CC=2  out:0
    ESP_RETURN_ON_ERROR  CC=1  out:1
    add_status  CC=1  out:2
    add_trace  CC=29  out:17
    app_main  CC=2  out:10
    apply_motion_limits  CC=3  out:6
    cJSON_AddBoolToObject  CC=2  out:1
    cJSON_AddNumberToObject  CC=6  out:4
    cJSON_Delete  CC=1  out:1
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb  [34 funcs]
    ESP_ERROR_CHECK  CC=1  out:1
    ESP_LOGI  CC=1  out:1
    ESP_LOGW  CC=1  out:1
    client_event_cb  CC=5  out:2
    client_task  CC=2  out:5
    control  CC=15  out:11
    ctrl_cb  CC=2  out:1
    daemon_task  CC=2  out:1
    le16  CC=1  out:0
    le32  CC=1  out:0
  src.host.cmd.uritic-host.main  [37 funcs]
    Dispatch  CC=32  out:20
    RunForever  CC=6  out:5
    boolFrom  CC=6  out:1
    clamp64  CC=3  out:0
    connect  CC=6  out:11
    errResp  CC=1  out:0
    exampleMoveCall  CC=1  out:0
    getenvDefault  CC=2  out:1
    handleCall  CC=8  out:12
    handleContract  CC=3  out:5
  src.web.app  [9 funcs]
    baseReq  CC=1  out:2
    client  CC=1  out:1
    connectMqtt  CC=6  out:10
    mqttTopics  CC=2  out:5
    req  CC=1  out:1
    setRequest  CC=1  out:1
    show  CC=2  out:1
    topics  CC=1  out:1
    txt  CC=2  out:2
  src.web.mqtt-ws-mini  [19 funcs]
    body  CC=2  out:5
    bytes  CC=2  out:5
    connect  CC=7  out:19
    disconnect  CC=2  out:4
    id  CC=1  out:1
    off  CC=3  out:2
    payload  CC=3  out:2
    pl  CC=1  out:2
    proto  CC=1  out:2
    publish  CC=2  out:5

EDGES:
  src.web.mqtt-ws-mini.encString → src.web.mqtt-ws-mini.utf8
  src.web.mqtt-ws-mini.packet → src.web.mqtt-ws-mini.concat
  src.web.mqtt-ws-mini.packet → src.web.mqtt-ws-mini.encRemainingLength
  src.web.mqtt-ws-mini.MiniMqttWs.connect → src.web.mqtt-ws-mini.encString
  src.web.mqtt-ws-mini.MiniMqttWs.connect → src.web.mqtt-ws-mini.concat
  src.web.mqtt-ws-mini.MiniMqttWs.connect → src.web.mqtt-ws-mini.packet
  src.web.mqtt-ws-mini.MiniMqttWs.connect → src.web.mqtt-ws-mini.MiniMqttWs.setState
  src.web.mqtt-ws-mini.MiniMqttWs.proto → src.web.mqtt-ws-mini.MiniMqttWs.setState
  src.web.mqtt-ws-mini.MiniMqttWs.vh → src.web.mqtt-ws-mini.MiniMqttWs.setState
  src.web.mqtt-ws-mini.MiniMqttWs.pl → src.web.mqtt-ws-mini.MiniMqttWs.setState
  src.web.mqtt-ws-mini.MiniMqttWs.body → src.web.mqtt-ws-mini.MiniMqttWs.disconnect
  src.web.mqtt-ws-mini.MiniMqttWs.body → src.web.mqtt-ws-mini.MiniMqttWs.sendRaw
  src.web.mqtt-ws-mini.MiniMqttWs.body → src.web.mqtt-ws-mini.packet
  src.web.mqtt-ws-mini.MiniMqttWs.off → src.web.mqtt-ws-mini.MiniMqttWs.sendRaw
  src.web.mqtt-ws-mini.MiniMqttWs.payload → src.web.mqtt-ws-mini.MiniMqttWs.sendRaw
  src.web.mqtt-ws-mini.MiniMqttWs.subscribe → src.web.mqtt-ws-mini.concat
  src.web.mqtt-ws-mini.MiniMqttWs.subscribe → src.web.mqtt-ws-mini.encString
  src.web.mqtt-ws-mini.MiniMqttWs.subscribe → src.web.mqtt-ws-mini.MiniMqttWs.sendRaw
  src.web.mqtt-ws-mini.MiniMqttWs.subscribe → src.web.mqtt-ws-mini.packet
  src.web.mqtt-ws-mini.MiniMqttWs.id → src.web.mqtt-ws-mini.MiniMqttWs.publish
  src.web.mqtt-ws-mini.MiniMqttWs.publish → src.web.mqtt-ws-mini.utf8
  src.web.mqtt-ws-mini.MiniMqttWs.publish → src.web.mqtt-ws-mini.concat
  src.web.mqtt-ws-mini.MiniMqttWs.publish → src.web.mqtt-ws-mini.encString
  src.web.mqtt-ws-mini.MiniMqttWs.publish → src.web.mqtt-ws-mini.MiniMqttWs.sendRaw
  src.web.mqtt-ws-mini.MiniMqttWs.publish → src.web.mqtt-ws-mini.packet
  src.web.mqtt-ws-mini.MiniMqttWs.bytes → src.web.mqtt-ws-mini.MiniMqttWs.disconnect
  src.web.mqtt-ws-mini.MiniMqttWs.bytes → src.web.mqtt-ws-mini.MiniMqttWs.sendRaw
  src.web.mqtt-ws-mini.MiniMqttWs.bytes → src.web.mqtt-ws-mini.packet
  src.web.mqtt-ws-mini.MiniMqttWs.disconnect → src.web.mqtt-ws-mini.MiniMqttWs.sendRaw
  src.web.mqtt-ws-mini.MiniMqttWs.disconnect → src.web.mqtt-ws-mini.packet
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_start → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.ESP_ERROR_CHECK
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_start → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.xTaskCreatePinnedToCore
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_get_status → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.memset
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_get_status → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.read_block
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_get_status → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.le16
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_get_status → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.le32
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_energize → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.quick
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_exit_safe_start → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.quick
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_deenergize → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.quick
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_halt_and_hold → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.quick
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_go_home → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.write7
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_set_target_position → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.write32
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_set_max_speed → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.write32
  src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_set_max_accel → src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.write32
  host.cmd.uritic-host.main.main → host.cmd.uritic-host.main.getenvDefault
  host.cmd.uritic-host.main.main → host.cmd.uritic-host.main.writeJSON
  host.cmd.uritic-host.main.handleCall → host.cmd.uritic-host.main.writeJSON
  host.cmd.uritic-host.main.handleCall → host.cmd.uritic-host.main.errResp
  host.cmd.uritic-host.main.handleCall → host.cmd.uritic-host.main.dispatch
  host.cmd.uritic-host.main.dispatch → host.cmd.uritic-host.main.parseStepperURI
```

## Test Contracts

*Scenarios as contract signatures — what the system guarantees.*

### Api (1)

**`Auto-generated API Smoke Tests`**
- assert `_status < 500`
- assert `_status >= 200`
- detectors: ConfigEndpointDetector

## Intent

Markpact Pololu Tic T249 Stepper Runtime Example
