# Markpact Pololu Tic T249 Stepper Runtime Example

SUMD - Structured Unified Markdown Descriptor for AI-aware project refactorization

## Contents

- [Metadata](#metadata)
- [Architecture](#architecture)
- [Workflows](#workflows)
- [Call Graph](#call-graph)
- [Test Contracts](#test-contracts)
- [Refactoring Analysis](#refactoring-analysis)
- [Intent](#intent)

## Metadata

- **name**: `markpact-pololu`
- **version**: `0.0.0`
- **ecosystem**: SUMD + DOQL + testql + taskfile
- **generated_from**: Makefile, testql(1), app.doql.less, .env.example, docker-compose.yml, project/(5 analysis files)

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

## Workflows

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

## Refactoring Analysis

*Pre-refactoring snapshot — use this section to identify targets. Generated from `project/` toon files.*

### Call Graph & Complexity (`project/calls.toon.yaml`)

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

### Code Analysis (`project/analysis.toon.yaml`)

```toon markpact:analysis path=project/analysis.toon.yaml
# code2llm | 51f 3983L | shell:20,yaml:9,conf:4,yml:3,txt:2,ini:2,javascript:2,c:2,go:2,cpp:2,python:1 | 2026-06-18
# generated in 0.01s
# CC̅=3.5 | critical:8/224 | dups:0 | cycles:8

HEALTH[17]:
  🔴 GOD   src/host/cmd/uritic-host/main.go = 880L, 7 classes, 43m, max CC=32
  🔴 CYCLE Circular dependency detected: src.firmware.esp32p4-usb-http-mqtt.main.main.cJSON_AddNumberToObject -> src.firmware.esp32p4-usb-http-mqtt.main.main.apply_motion_limits. This indicates high coupling and may lead to infinite recursion or initialization issues.
  🔴 CYCLE Circular dependency detected: src.firmware.esp32-i2c-http-mqtt.src.main.F -> src.firmware.esp32-i2c-http-mqtt.src.main.setupWiFi -> src.firmware.esp32-i2c-http-mqtt.src.main.htmlPage. This indicates high coupling and may lead to infinite recursion or initialization issues.
  🔴 CYCLE Circular dependency detected: src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.quick -> src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.control -> src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.xSemaphoreGive. This indicates high coupling and may lead to infinite recursion or initialization issues.
  🔴 CYCLE Circular dependency detected: src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.quick -> src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.control -> src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.usb_host_transfer_free. This indicates high coupling and may lead to infinite recursion or initialization issues.
  🔴 CYCLE Circular dependency detected: src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.quick -> src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.control -> src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.vSemaphoreDelete. This indicates high coupling and may lead to infinite recursion or initialization issues.
  🔴 CYCLE Circular dependency detected: src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.xSemaphoreGive -> src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.control. This indicates high coupling and may lead to infinite recursion or initialization issues.
  🔴 CYCLE Circular dependency detected: src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.usb_host_transfer_free -> src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.control. This indicates high coupling and may lead to infinite recursion or initialization issues.
  🔴 CYCLE Circular dependency detected: src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.control -> src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.vSemaphoreDelete. This indicates high coupling and may lead to infinite recursion or initialization issues.
  🟡 CC    dispatch CC=26 (limit:15)
  🟡 CC    handleUriCallJson CC=36 (limit:15)
  🟡 CC    control CC=15 (limit:15)
  🟡 CC    add_trace CC=29 (limit:15)
  🟡 CC    handleUriCall CC=37 (limit:15)
  🟡 CC    Dispatch CC=32 (limit:15)
  🟡 CC    run CC=17 (limit:15)
  🟡 CC    profile_transport CC=21 (limit:15)

REFACTOR[3]:
  1. split src/host/cmd/uritic-host/main.go  (god module)
  2. split 8 high-CC methods  (CC>15)
  3. break 8 circular dependencies

PIPELINES[60]:
  [1] Src [out]: out
      PURITY: 100% pure
  [2] Src [connect]: connect → encString → utf8
      PURITY: 100% pure
  [3] Src [proto]: proto → setState
      PURITY: 100% pure
  [4] Src [vh]: vh → setState
      PURITY: 100% pure
  [5] Src [pl]: pl → setState
      PURITY: 100% pure
  [6] Src [body]: body → disconnect → sendRaw
      PURITY: 100% pure
  [7] Src [off]: off → sendRaw
      PURITY: 100% pure
  [8] Src [payload]: payload → sendRaw
      PURITY: 100% pure
  [9] Src [subscribe]: subscribe → concat
      PURITY: 100% pure
  [10] Src [id]: id → publish → utf8
      PURITY: 100% pure
  [11] Src [bytes]: bytes → disconnect → sendRaw
      PURITY: 100% pure
  [12] Src [tic_usb_get_status]: tic_usb_get_status → memset
      PURITY: 100% pure
  [13] Src [tic_usb_energize]: tic_usb_energize → quick → control → xSemaphoreTake
      PURITY: 100% pure
  [14] Src [tic_usb_exit_safe_start]: tic_usb_exit_safe_start → quick → control → xSemaphoreTake
      PURITY: 100% pure
  [15] Src [tic_usb_deenergize]: tic_usb_deenergize → quick → control → xSemaphoreTake
      PURITY: 100% pure
  [16] Src [tic_usb_halt_and_hold]: tic_usb_halt_and_hold → quick → control → xSemaphoreTake
      PURITY: 100% pure
  [17] Src [tic_usb_go_home]: tic_usb_go_home → write7 → control → xSemaphoreTake
      PURITY: 100% pure
  [18] Src [tic_usb_set_target_position]: tic_usb_set_target_position → write32 → control → xSemaphoreTake
      PURITY: 100% pure
  [19] Src [tic_usb_set_max_speed]: tic_usb_set_max_speed → write32 → control → xSemaphoreTake
      PURITY: 100% pure
  [20] Src [tic_usb_set_max_accel]: tic_usb_set_max_accel → write32 → control → xSemaphoreTake
      PURITY: 100% pure
  [21] Src [main]: main → getenvDefault
      PURITY: 100% pure
  [22] Src [handleCall]: handleCall → writeJSON
      PURITY: 100% pure
  [23] Src [server]: server → jsonBool
      PURITY: 100% pure
  [24] Src [mqtt]: mqtt → jsonBool
      PURITY: 100% pure
  [25] Src [tic]: tic → jsonBool
      PURITY: 100% pure
  [26] Src [handleHttpCall]: handleHttpCall → sendCors
      PURITY: 100% pure
  [27] Src [mqttCallback]: mqttCallback → t → ensureMqtt
      PURITY: 100% pure
  [28] Src [setup]: setup → delay → htmlPage → F → ...(1 more)
      PURITY: 100% pure
  [29] Src [loop]: loop → ensureMqtt
      PURITY: 100% pure
  [30] Src [daemon_task]: daemon_task → usb_host_lib_handle_events → client_event_cb → usb_host_device_close → ...(7 more)
      PURITY: 100% pure
  [31] Src [ESP_LOGI]: ESP_LOGI → client_task → ESP_ERROR_CHECK → ctrl_cb → ...(4 more)
      PURITY: 100% pure
  [32] Src [mqttClient]: mqttClient
      PURITY: 100% pure
  [33] Src [mqttConnected]: mqttConnected
      PURITY: 100% pure
  [34] Src [getRequest]: getRequest
      PURITY: 100% pure
  [35] Src [baseReq]: baseReq → setRequest
      PURITY: 100% pure
  [36] Src [req]: req → show
      PURITY: 100% pure
  [37] Src [res]: res
      PURITY: 100% pure
  [38] Src [txt]: txt → show
      PURITY: 100% pure
  [39] Src [connectMqtt]: connectMqtt → mqttTopics
      PURITY: 100% pure
  [40] Src [topics]: topics → show
      PURITY: 100% pure
  [41] Src [client]: client → show
      PURITY: 100% pure
  [42] Src [get_bool]: get_bool
      PURITY: 100% pure
  [43] Src [json_print]: json_print → http_options → httpd_resp_set_hdr → http_root → ...(2 more)
      PURITY: 100% pure
  [44] Src [parse_stepper_uri]: parse_stepper_uri → snprintf → cJSON_Delete → http_options → ...(4 more)
      PURITY: 100% pure
  [45] Src [httpd_register_uri_handler]: httpd_register_uri_handler
      PURITY: 100% pure
  [46] Src [mqtt_event]: mqtt_event → snprintf → cJSON_Delete → http_options → ...(4 more)
      PURITY: 100% pure
  [47] Src [esp_mqtt_client_register_event]: esp_mqtt_client_register_event → app_main → ESP_ERROR_CHECK
      PURITY: 100% pure
  [48] Src [esp_mqtt_client_start]: esp_mqtt_client_start → app_main → ESP_ERROR_CHECK
      PURITY: 100% pure
  [49] Src [server]: server → jsonBool
      PURITY: 100% pure
  [50] Src [tic]: tic → jsonBool
      PURITY: 100% pure

LAYERS:
  host/                           CC̄=5.2    ←in:0  →out:0
  │ !! main.go                    359L  5C   18m  CC=26     ←0
  │
  esp32/                          CC̄=4.8    ←in:0  →out:0
  │ !! main.cpp                   291L  0C   18m  CC=37     ←0
  │ platformio.ini              13L  0C    0m  CC=0.0    ←0
  │
  scripts/                        CC̄=4.0    ←in:0  →out:0
  │ integration-test.sh        247L  0C    4m  CC=0.0    ←0
  │ !! generate-urisys-runtime    205L  0C    7m  CC=21     ←0
  │ run-urisys-flow.sh          37L  0C    0m  CC=0.0    ←0
  │ build-host.sh               31L  0C    1m  CC=0.0    ←0
  │ build-esp32.sh              26L  0C    0m  CC=0.0    ←0
  │ ci-markpact.sh              24L  0C    0m  CC=0.0    ←0
  │ smoke-host-mock.sh          18L  0C    0m  CC=0.0    ←0
  │ docker-up.sh                17L  0C    0m  CC=0.0    ←0
  │ build-esp32p4-usb.sh        15L  0C    0m  CC=0.0    ←0
  │ build-all.sh                14L  0C    0m  CC=0.0    ←0
  │ docker-smoke-mqtt.sh        13L  0C    0m  CC=0.0    ←0
  │ docker-smoke-http.sh        10L  0C    0m  CC=0.0    ←0
  │ run-rpi3-http-mqtt.sh        8L  0C    0m  CC=0.0    ←0
  │ run-linux-http-mqtt.sh       8L  0C    0m  CC=0.0    ←0
  │ flash-esp32.sh               5L  0C    0m  CC=0.0    ←0
  │ docker-build.sh              4L  0C    0m  CC=0.0    ←0
  │ docker-down.sh               4L  0C    0m  CC=0.0    ←0
  │ docker-smoke-routes.sh       4L  0C    0m  CC=0.0    ←0
  │ docker-tic-list.sh           4L  0C    0m  CC=0.0    ←0
  │
  src/                            CC̄=3.1    ←in:0  →out:0
  │ !! main.go                    880L  7C   43m  CC=32     ←0
  │ !! main.cpp                   295L  0C   23m  CC=36     ←0
  │ !! main.c                     258L  0C   35m  CC=29     ←0
  │ !! tic_usb.c                  189L  0C   34m  CC=15     ←0
  │ mqtt-ws-mini.js             85L  1C   28m  CC=7      ←0
  │ app.js                      85L  0C   13m  CC=6      ←0
  │ platformio.ini              14L  0C    0m  CC=0.0    ←0
  │ CMakeLists.txt               8L  0C    0m  CC=0.0    ←0
  │ CMakeLists.txt               5L  0C    0m  CC=0.0    ←0
  │ idf_component.yml            2L  0C    0m  CC=0.0    ←0
  │
  ./                              CC̄=0.0    ←in:0  →out:0
  │ docker-compose.yml         114L  0C    0m  CC=0.0    ←0
  │ project.sh                  63L  0C    0m  CC=0.0    ←0
  │ Makefile                    35L  0C    0m  CC=0.0    ←0
  │ docker-compose.usbip.yml    21L  0C    0m  CC=0.0    ←0
  │ tree.sh                      1L  0C    0m  CC=0.0    ←0
  │
  docker/                         CC̄=0.0    ←in:0  →out:0
  │ Dockerfile                  76L  0C    0m  CC=0.0    ←0
  │ nginx.conf                  27L  0C    0m  CC=0.0    ←0
  │ mosquitto.conf              12L  0C    0m  CC=0.0    ←0
  │
  mqtt/                           CC̄=0.0    ←in:0  →out:0
  │ mosquitto.conf              12L  0C    0m  CC=0.0    ←0
  │ mosquitto-websocket.conf    12L  0C    0m  CC=0.0    ←0
  │
  flows/                          CC̄=0.0    ←in:0  →out:0
  │ tic-t249-hybrid-pc-esp32.uri.flow.yaml    44L  0C    0m  CC=0.0    ←0
  │ tic-t249-safe-relative-move.uri.flow.yaml    34L  0C    0m  CC=0.0    ←0
  │
  profiles/                       CC̄=0.0    ←in:0  →out:0
  │ targets.yaml               142L  0C    0m  CC=0.0    ←0
  │ urisys.runtime.hybrid.yaml    85L  0C    0m  CC=0.0    ←0
  │ stepper.payload.schema.yaml    34L  0C    0m  CC=0.0    ←0
  │ urisys.runtime.mqtt-pc.yaml    30L  0C    0m  CC=0.0    ←0
  │ urisys.runtime.esp32-only.yaml    28L  0C    0m  CC=0.0    ←0
  │ urisys.runtime.pc-only.yaml    28L  0C    0m  CC=0.0    ←0
  │ edge.config.yaml             7L  0C    0m  CC=0.0    ←0
  │

COUPLING: no cross-package imports detected

EXTERNAL:
  validation: run `vallm batch .` → validation.toon
  duplication: run `redup scan .` → duplication.toon
```

### Duplication (`project/duplication.toon.yaml`)

```toon markpact:analysis path=project/duplication.toon.yaml
# redup/duplication | 0 groups | 1f 205L | 2026-06-18

SUMMARY:
  files_scanned: 1
  total_lines:   205
  dup_groups:    0
  dup_fragments: 0
  saved_lines:   0
  scan_ms:       4239
```

### Evolution / Churn (`project/evolution.toon.yaml`)

```toon markpact:analysis path=project/evolution.toon.yaml
# code2llm/evolution | 212 func | 8f | 2026-06-18
# generated in 0.00s

NEXT[8] (ranked by impact):
  [1] !! SPLIT           src/host/cmd/uritic-host/main.go
      WHY: 880L, 7 classes, max CC=32
      EFFORT: ~4h  IMPACT: 28160

  [2] !! SPLIT-FUNC      handleUriCall  CC=37  fan=33
      WHY: CC=37 exceeds 15
      EFFORT: ~1h  IMPACT: 1221

  [3] !! SPLIT-FUNC      handleUriCallJson  CC=36  fan=25
      WHY: CC=36 exceeds 15
      EFFORT: ~1h  IMPACT: 900

  [4] !! SPLIT-FUNC      Dispatch  CC=32  fan=20
      WHY: CC=32 exceeds 15
      EFFORT: ~1h  IMPACT: 640

  [5] !! SPLIT-FUNC      add_trace  CC=29  fan=17
      WHY: CC=29 exceeds 15
      EFFORT: ~1h  IMPACT: 493

  [6] !! SPLIT-FUNC      dispatch  CC=26  fan=18
      WHY: CC=26 exceeds 15
      EFFORT: ~1h  IMPACT: 468

  [7] !  SPLIT-FUNC      run  CC=17  fan=12
      WHY: CC=17 exceeds 15
      EFFORT: ~1h  IMPACT: 204

  [8] !  SPLIT-FUNC      control  CC=15  fan=11
      WHY: CC=15 exceeds 15
      EFFORT: ~1h  IMPACT: 165


RISKS[1]:
  ⚠ Splitting src/host/cmd/uritic-host/main.go may break 43 import paths

METRICS-TARGET:
  CC̄:          3.4 → ≤2.4
  max-CC:      37 → ≤18
  god-modules: 1 → 0
  high-CC(≥15): 7 → ≤3
  hub-types:   0 → ≤0

PATTERNS (language parser shared logic):
  _extract_declarations() in base.py — unified extraction for:
    - TypeScript: interfaces, types, classes, functions, arrow funcs
    - PHP: namespaces, traits, classes, functions, includes
    - Ruby: modules, classes, methods, requires
    - C++: classes, structs, functions, #includes
    - C#: classes, interfaces, methods, usings
    - Java: classes, interfaces, methods, imports
    - Go: packages, functions, structs
    - Rust: modules, functions, traits, use statements

  Shared regex patterns per language:
    - import: language-specific import/require/using patterns
    - class: class/struct/trait declarations with inheritance
    - function: function/method signatures with visibility
    - brace_tracking: for C-family languages ({ })
    - end_keyword_tracking: for Ruby (module/class/def...end)

  Benefits:
    - Consistent extraction logic across all languages
    - Reduced code duplication (~70% reduction in parser LOC)
    - Easier maintenance: fix once, apply everywhere
    - Standardized FunctionInfo/ClassInfo models

HISTORY:
  (first run — no previous data)
```

## Intent

Markpact Pololu Tic T249 Stepper Runtime Example
