# System Architecture Analysis
<!-- generated in 0.00s -->

## Overview

- **Project**: /home/tom/github/tellmesh/markpact-pololu
- **Primary Language**: shell
- **Languages**: shell: 20, yaml: 9, conf: 4, yml: 3, txt: 2
- **Analysis Mode**: static
- **Total Functions**: 224
- **Total Classes**: 13
- **Modules**: 51
- **Entry Points**: 72

## Architecture by Module

### src.firmware.esp32p4-usb-http-mqtt.main.main
- **Functions**: 96
- **File**: `main.c`

### src.host.cmd.uritic-host.main
- **Functions**: 43
- **Classes**: 7
- **File**: `main.go`

### src.firmware.esp32p4-usb-http-mqtt.main.tic_usb
- **Functions**: 39
- **File**: `tic_usb.c`

### esp32.src.main
- **Functions**: 36
- **File**: `main.cpp`

### src.firmware.esp32-i2c-http-mqtt.src.main
- **Functions**: 34
- **File**: `main.cpp`

### src.web.mqtt-ws-mini
- **Functions**: 32
- **Classes**: 1
- **File**: `mqtt-ws-mini.js`

### host.cmd.uritic-host.main
- **Functions**: 18
- **Classes**: 5
- **File**: `main.go`

### src.web.app
- **Functions**: 15
- **File**: `app.js`

### scripts.generate-urisys-runtime
- **Functions**: 7
- **File**: `generate-urisys-runtime.py`

### scripts.integration-test
- **Functions**: 5
- **File**: `integration-test.sh`

### scripts.build-host
- **Functions**: 1
- **File**: `build-host.sh`

## Key Entry Points

Main execution flows into the system:

### esp32.src.main.handleUriCall
- **Calls**: esp32.src.main.method, esp32.src.main.send, esp32.src.main.in, esp32.src.main.deserializeJson, esp32.src.main.arg, esp32.src.main.sendError, esp32.src.main.c_str, esp32.src.main.jsonString

### src.host.cmd.uritic-host.main.main
- **Calls**: src.host.cmd.uritic-host.main.String, src.host.cmd.uritic-host.main.getenvDefault, src.host.cmd.uritic-host.main.Getenv, src.host.cmd.uritic-host.main.Bool, src.host.cmd.uritic-host.main.Int64, src.host.cmd.uritic-host.main.base, src.host.cmd.uritic-host.main.hostnameShort, src.host.cmd.uritic-host.main.Parse

### src.web.mqtt-ws-mini.MiniMqttWs.connect
- **Calls**: src.web.mqtt-ws-mini.Promise, src.web.mqtt-ws-mini.WebSocket, src.web.mqtt-ws-mini.encString, src.web.mqtt-ws-mini.concat, src.web.mqtt-ws-mini.Uint8Array, src.web.mqtt-ws-mini.send, src.web.mqtt-ws-mini.packet, src.web.mqtt-ws-mini.MiniMqttWs.setState

### scripts.generate-urisys-runtime.main
- **Calls**: argparse.ArgumentParser, parser.add_argument, parser.add_argument, parser.add_argument, parser.parse_args, scripts.generate-urisys-runtime.load_targets, PROFILE_MAP.values, yaml.safe_dump

### host.cmd.uritic-host.main.main
- **Calls**: host.cmd.uritic-host.main.String, host.cmd.uritic-host.main.getenvDefault, host.cmd.uritic-host.main.Getenv, host.cmd.uritic-host.main.Bool, host.cmd.uritic-host.main.Int64, host.cmd.uritic-host.main.Parse, host.cmd.uritic-host.main.HandleFunc, host.cmd.uritic-host.main.func

### src.host.cmd.uritic-host.main.handleCall
- **Calls**: src.host.cmd.uritic-host.main.func, src.host.cmd.uritic-host.main.WriteHeader, src.host.cmd.uritic-host.main.writeJSON, src.host.cmd.uritic-host.main.errResp, src.host.cmd.uritic-host.main.Close, src.host.cmd.uritic-host.main.NewDecoder, src.host.cmd.uritic-host.main.UseNumber, src.host.cmd.uritic-host.main.Decode

### host.cmd.uritic-host.main.handleCall
- **Calls**: host.cmd.uritic-host.main.func, host.cmd.uritic-host.main.writeJSON, host.cmd.uritic-host.main.errResp, host.cmd.uritic-host.main.Close, host.cmd.uritic-host.main.NewDecoder, host.cmd.uritic-host.main.UseNumber, host.cmd.uritic-host.main.Decode, host.cmd.uritic-host.main.Error

### src.web.app.connectMqtt
- **Calls**: src.web.app.Error, src.web.app.mqttTopics, src.web.app.random, src.web.app.toString, src.web.app.slice, src.web.app.MiniMqttWs, src.web.app.show, src.web.app.parse

### src.firmware.esp32p4-usb-http-mqtt.main.main.mqtt_event
- **Calls**: src.firmware.esp32p4-usb-http-mqtt.main.main.snprintf, src.firmware.esp32p4-usb-http-mqtt.main.main.sizeof, src.firmware.esp32p4-usb-http-mqtt.main.main.esp_mqtt_client_subscribe, src.firmware.esp32p4-usb-http-mqtt.main.main.ESP_LOGI, src.firmware.esp32p4-usb-http-mqtt.main.main.topic_copy, src.firmware.esp32p4-usb-http-mqtt.main.main.free, src.firmware.esp32p4-usb-http-mqtt.main.main.strncmp, src.firmware.esp32p4-usb-http-mqtt.main.main.strlen

### src.firmware.esp32-i2c-http-mqtt.src.main.mqttCallback
- **Calls**: src.firmware.esp32-i2c-http-mqtt.src.main.t, src.firmware.esp32-i2c-http-mqtt.src.main.base, src.firmware.esp32-i2c-http-mqtt.src.main.startsWith, src.firmware.esp32-i2c-http-mqtt.src.main.substring, src.firmware.esp32-i2c-http-mqtt.src.main.length, src.firmware.esp32-i2c-http-mqtt.src.main.reserve, src.firmware.esp32-i2c-http-mqtt.src.main.handleUriCallJson, src.firmware.esp32-i2c-http-mqtt.src.main.publish

### src.firmware.esp32-i2c-http-mqtt.src.main.setup
- **Calls**: src.firmware.esp32-i2c-http-mqtt.src.main.begin, src.firmware.esp32-i2c-http-mqtt.src.main.delay, src.firmware.esp32-i2c-http-mqtt.src.main.setupWiFi, src.firmware.esp32-i2c-http-mqtt.src.main.on, src.firmware.esp32-i2c-http-mqtt.src.main.send, src.firmware.esp32-i2c-http-mqtt.src.main.htmlPage, src.firmware.esp32-i2c-http-mqtt.src.main.sendCors, src.firmware.esp32-i2c-http-mqtt.src.main.setServer

### src.firmware.esp32p4-usb-http-mqtt.main.main.parse_stepper_uri
- **Calls**: src.firmware.esp32p4-usb-http-mqtt.main.main.strncmp, src.firmware.esp32p4-usb-http-mqtt.main.main.strlen, src.firmware.esp32p4-usb-http-mqtt.main.main.strchr, src.firmware.esp32p4-usb-http-mqtt.main.main.snprintf, src.firmware.esp32p4-usb-http-mqtt.main.main.sscanf, src.firmware.esp32p4-usb-http-mqtt.main.main.strcmp, src.firmware.esp32p4-usb-http-mqtt.main.main.strlcpy

### esp32.src.main.setup
- **Calls**: esp32.src.main.begin, esp32.src.main.delay, esp32.src.main.setProduct, esp32.src.main.setupWiFi, esp32.src.main.on, esp32.src.main.send, esp32.src.main.printf

### src.web.mqtt-ws-mini.MiniMqttWs.body
- **Calls**: src.web.mqtt-ws-mini.MiniMqttWs.disconnect, src.web.mqtt-ws-mini.MiniMqttWs.sendRaw, src.web.mqtt-ws-mini.packet, src.web.mqtt-ws-mini.Uint8Array, src.web.mqtt-ws-mini.close

### src.web.mqtt-ws-mini.MiniMqttWs.subscribe
- **Calls**: src.web.mqtt-ws-mini.concat, src.web.mqtt-ws-mini.Uint8Array, src.web.mqtt-ws-mini.encString, src.web.mqtt-ws-mini.MiniMqttWs.sendRaw, src.web.mqtt-ws-mini.packet

### src.web.mqtt-ws-mini.MiniMqttWs.bytes
- **Calls**: src.web.mqtt-ws-mini.MiniMqttWs.disconnect, src.web.mqtt-ws-mini.MiniMqttWs.sendRaw, src.web.mqtt-ws-mini.packet, src.web.mqtt-ws-mini.Uint8Array, src.web.mqtt-ws-mini.close

### src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_get_status
- **Calls**: src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.memset, src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.sizeof, src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.read_block, src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.le16, src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.le32

### src.firmware.esp32-i2c-http-mqtt.src.main.handleHttpCall
- **Calls**: src.firmware.esp32-i2c-http-mqtt.src.main.sendCors, src.firmware.esp32-i2c-http-mqtt.src.main.method, src.firmware.esp32-i2c-http-mqtt.src.main.send, src.firmware.esp32-i2c-http-mqtt.src.main.handleUriCallJson, src.firmware.esp32-i2c-http-mqtt.src.main.arg

### src.host.cmd.uritic-host.main.handleExamples
- **Calls**: src.host.cmd.uritic-host.main.writeOptions, src.host.cmd.uritic-host.main.writeJSON, src.host.cmd.uritic-host.main.errResp, src.host.cmd.uritic-host.main.exampleMoveCall, src.host.cmd.uritic-host.main.getenvDefault

### src.host.cmd.uritic-host.main.handleContract
- **Calls**: src.host.cmd.uritic-host.main.writeOptions, src.host.cmd.uritic-host.main.writeJSON, src.host.cmd.uritic-host.main.errResp, src.host.cmd.uritic-host.main.getenvDefault, src.host.cmd.uritic-host.main.exampleMoveCall

### src.host.cmd.uritic-host.main.handleRoutes
- **Calls**: src.host.cmd.uritic-host.main.writeOptions, src.host.cmd.uritic-host.main.writeJSON, src.host.cmd.uritic-host.main.errResp, src.host.cmd.uritic-host.main.getenvDefault

### src.firmware.esp32-i2c-http-mqtt.src.main.server
- **Calls**: src.firmware.esp32-i2c-http-mqtt.src.main.jsonBool, src.firmware.esp32-i2c-http-mqtt.src.main.isNull, src.firmware.esp32-i2c-http-mqtt.src.main.toLowerCase

### src.firmware.esp32-i2c-http-mqtt.src.main.mqtt
- **Calls**: src.firmware.esp32-i2c-http-mqtt.src.main.jsonBool, src.firmware.esp32-i2c-http-mqtt.src.main.isNull, src.firmware.esp32-i2c-http-mqtt.src.main.toLowerCase

### src.firmware.esp32-i2c-http-mqtt.src.main.tic
- **Calls**: src.firmware.esp32-i2c-http-mqtt.src.main.jsonBool, src.firmware.esp32-i2c-http-mqtt.src.main.isNull, src.firmware.esp32-i2c-http-mqtt.src.main.toLowerCase

### src.firmware.esp32p4-usb-http-mqtt.main.main.get_bool
- **Calls**: src.firmware.esp32p4-usb-http-mqtt.main.main.cJSON_GetObjectItem, src.firmware.esp32p4-usb-http-mqtt.main.main.cJSON_IsBool, src.firmware.esp32p4-usb-http-mqtt.main.main.cJSON_IsTrue

### src.firmware.esp32p4-usb-http-mqtt.main.main.httpd_register_uri_handler
- **Calls**: src.firmware.esp32p4-usb-http-mqtt.main.main.topic_copy, src.firmware.esp32p4-usb-http-mqtt.main.main.calloc, src.firmware.esp32p4-usb-http-mqtt.main.main.memcpy

### esp32.src.main.server
- **Calls**: esp32.src.main.jsonBool, esp32.src.main.isNull, esp32.src.main.toLowerCase

### esp32.src.main.tic
- **Calls**: esp32.src.main.jsonBool, esp32.src.main.isNull, esp32.src.main.toLowerCase

### src.web.mqtt-ws-mini.MiniMqttWs.proto
- **Calls**: src.web.mqtt-ws-mini.clearInterval, src.web.mqtt-ws-mini.MiniMqttWs.setState

### src.web.mqtt-ws-mini.MiniMqttWs.vh
- **Calls**: src.web.mqtt-ws-mini.clearInterval, src.web.mqtt-ws-mini.MiniMqttWs.setState

## Process Flows

Key execution flows identified:

### Flow 1: handleUriCall
```
handleUriCall [esp32.src.main]
```

### Flow 2: main
```
main [src.host.cmd.uritic-host.main]
  └─> getenvDefault
```

### Flow 3: connect
```
connect [src.web.mqtt-ws-mini.MiniMqttWs]
```

### Flow 4: handleCall
```
handleCall [src.host.cmd.uritic-host.main]
```

### Flow 5: connectMqtt
```
connectMqtt [src.web.app]
  └─> mqttTopics
```

### Flow 6: mqtt_event
```
mqtt_event [src.firmware.esp32p4-usb-http-mqtt.main.main]
  └─> snprintf
      └─> cJSON_Delete
          └─> http_options
```

### Flow 7: mqttCallback
```
mqttCallback [src.firmware.esp32-i2c-http-mqtt.src.main]
  └─> t
      └─> ensureMqtt
  └─> base
      └─> ensureMqtt
```

### Flow 8: setup
```
setup [src.firmware.esp32-i2c-http-mqtt.src.main]
  └─> delay
```

### Flow 9: parse_stepper_uri
```
parse_stepper_uri [src.firmware.esp32p4-usb-http-mqtt.main.main]
```

### Flow 10: body
```
body [src.web.mqtt-ws-mini.MiniMqttWs]
  └─> disconnect
      └─> sendRaw
      └─ →> packet
          └─> concat
  └─> sendRaw
  └─ →> packet
      └─> concat
```

## Key Classes

### src.web.mqtt-ws-mini.MiniMqttWs
- **Methods**: 20
- **Key Methods**: src.web.mqtt-ws-mini.MiniMqttWs.setState, src.web.mqtt-ws-mini.MiniMqttWs.connect, src.web.mqtt-ws-mini.MiniMqttWs.proto, src.web.mqtt-ws-mini.MiniMqttWs.vh, src.web.mqtt-ws-mini.MiniMqttWs.pl, src.web.mqtt-ws-mini.MiniMqttWs.buf, src.web.mqtt-ws-mini.MiniMqttWs.type, src.web.mqtt-ws-mini.MiniMqttWs.mul, src.web.mqtt-ws-mini.MiniMqttWs.body, src.web.mqtt-ws-mini.MiniMqttWs.resolve

### host.cmd.uritic-host.main.CallRequest
- **Methods**: 0

### host.cmd.uritic-host.main.ErrorObject
- **Methods**: 0

### host.cmd.uritic-host.main.CallResponse
- **Methods**: 0

### host.cmd.uritic-host.main.Server
- **Methods**: 0

### host.cmd.uritic-host.main.ParsedURI
- **Methods**: 0

### src.host.cmd.uritic-host.main.CallRequest
- **Methods**: 0

### src.host.cmd.uritic-host.main.ErrorObject
- **Methods**: 0

### src.host.cmd.uritic-host.main.CallResponse
- **Methods**: 0

### src.host.cmd.uritic-host.main.Server
- **Methods**: 0

### src.host.cmd.uritic-host.main.ParsedURI
- **Methods**: 0

### src.host.cmd.uritic-host.main.MinimalMQTTClient
- **Methods**: 0

### src.host.cmd.uritic-host.main.MQTTCallEnvelope
- **Methods**: 0

## Data Transformation Functions

Key functions that process and transform data:

### host.cmd.uritic-host.main.parseStepperURI
- **Output to**: host.cmd.uritic-host.main.Parse, host.cmd.uritic-host.main.Errorf, host.cmd.uritic-host.main.Split, host.cmd.uritic-host.main.Trim, host.cmd.uritic-host.main.len

### host.cmd.uritic-host.main.parseCurrentPosition
- **Output to**: host.cmd.uritic-host.main.FindStringSubmatch, host.cmd.uritic-host.main.len, host.cmd.uritic-host.main.ParseInt

### src.firmware.esp32-i2c-http-mqtt.src.main.serializeJson
- **Output to**: src.firmware.esp32-i2c-http-mqtt.src.main.parseStepperUri

### src.firmware.esp32-i2c-http-mqtt.src.main.parseStepperUri
- **Output to**: src.firmware.esp32-i2c-http-mqtt.src.main.startsWith, src.firmware.esp32-i2c-http-mqtt.src.main.substring, src.firmware.esp32-i2c-http-mqtt.src.main.strlen, src.firmware.esp32-i2c-http-mqtt.src.main.indexOf, src.firmware.esp32-i2c-http-mqtt.src.main.length

### src.firmware.esp32p4-usb-http-mqtt.main.main.parse_stepper_uri
- **Output to**: src.firmware.esp32p4-usb-http-mqtt.main.main.strncmp, src.firmware.esp32p4-usb-http-mqtt.main.main.strlen, src.firmware.esp32p4-usb-http-mqtt.main.main.strchr, src.firmware.esp32p4-usb-http-mqtt.main.main.snprintf, src.firmware.esp32p4-usb-http-mqtt.main.main.sscanf

### esp32.src.main.serializeJson
- **Output to**: esp32.src.main.sendError

### esp32.src.main.parseStepperUri
- **Output to**: esp32.src.main.startsWith, esp32.src.main.length, esp32.src.main.indexOf, esp32.src.main.substring

### src.host.cmd.uritic-host.main.decodePublish
- **Output to**: src.host.cmd.uritic-host.main.len, src.host.cmd.uritic-host.main.int, src.host.cmd.uritic-host.main.Uint16, src.host.cmd.uritic-host.main.string

### src.host.cmd.uritic-host.main.parseStepperURI
- **Output to**: src.host.cmd.uritic-host.main.Parse, src.host.cmd.uritic-host.main.Errorf, src.host.cmd.uritic-host.main.Split, src.host.cmd.uritic-host.main.Trim, src.host.cmd.uritic-host.main.len

### src.host.cmd.uritic-host.main.parseCurrentPosition
- **Output to**: src.host.cmd.uritic-host.main.FindStringSubmatch, src.host.cmd.uritic-host.main.len, src.host.cmd.uritic-host.main.ParseInt

## Behavioral Patterns

### state_machine_MiniMqttWs
- **Type**: state_machine
- **Confidence**: 0.70
- **Functions**: src.web.mqtt-ws-mini.MiniMqttWs.setState, src.web.mqtt-ws-mini.MiniMqttWs.connect, src.web.mqtt-ws-mini.MiniMqttWs.proto, src.web.mqtt-ws-mini.MiniMqttWs.vh, src.web.mqtt-ws-mini.MiniMqttWs.pl

## Public API Surface

Functions exposed as public API (no underscore prefix):

- `esp32.src.main.handleUriCall` - 33 calls
- `src.firmware.esp32-i2c-http-mqtt.src.main.handleUriCallJson` - 25 calls
- `src.host.cmd.uritic-host.main.main` - 25 calls
- `scripts.generate-urisys-runtime.profile_transport` - 23 calls
- `src.host.cmd.uritic-host.main.Dispatch` - 20 calls
- `src.web.mqtt-ws-mini.MiniMqttWs.connect` - 19 calls
- `host.cmd.uritic-host.main.dispatch` - 18 calls
- `src.firmware.esp32p4-usb-http-mqtt.main.main.add_trace` - 17 calls
- `scripts.generate-urisys-runtime.build_resolver` - 15 calls
- `scripts.generate-urisys-runtime.main` - 15 calls
- `src.host.cmd.uritic-host.main.handleLegacyCallTopic` - 14 calls
- `host.cmd.uritic-host.main.main` - 12 calls
- `src.host.cmd.uritic-host.main.handleCall` - 12 calls
- `src.host.cmd.uritic-host.main.run` - 12 calls
- `src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.control` - 11 calls
- `src.host.cmd.uritic-host.main.connect` - 11 calls
- `host.cmd.uritic-host.main.handleCall` - 10 calls
- `host.cmd.uritic-host.main.runTiccmd` - 10 calls
- `src.web.app.connectMqtt` - 10 calls
- `src.firmware.esp32p4-usb-http-mqtt.main.main.mqtt_event` - 10 calls
- `src.firmware.esp32p4-usb-http-mqtt.main.main.app_main` - 10 calls
- `src.host.cmd.uritic-host.main.runTiccmd` - 10 calls
- `src.host.cmd.uritic-host.main.handleRequestTopic` - 10 calls
- `src.firmware.esp32-i2c-http-mqtt.src.main.mqttCallback` - 9 calls
- `src.firmware.esp32-i2c-http-mqtt.src.main.setup` - 9 calls
- `esp32.src.main.out` - 9 calls
- `esp32.src.main.addTrace` - 9 calls
- `src.host.cmd.uritic-host.main.subscribe` - 8 calls
- `src.firmware.esp32p4-usb-http-mqtt.main.main.parse_stepper_uri` - 7 calls
- `src.firmware.esp32p4-usb-http-mqtt.main.main.http_call` - 7 calls
- `esp32.src.main.setup` - 7 calls
- `src.host.cmd.uritic-host.main.publish` - 7 calls
- `src.host.cmd.uritic-host.main.pingLoop` - 7 calls
- `src.firmware.esp32p4-usb-http-mqtt.main.main.apply_motion_limits` - 6 calls
- `src.web.mqtt-ws-mini.MiniMqttWs.body` - 5 calls
- `src.web.mqtt-ws-mini.MiniMqttWs.subscribe` - 5 calls
- `src.web.mqtt-ws-mini.MiniMqttWs.publish` - 5 calls
- `src.web.mqtt-ws-mini.MiniMqttWs.bytes` - 5 calls
- `src.firmware.esp32p4-usb-http-mqtt.main.tic_usb.tic_usb_get_status` - 5 calls
- `host.cmd.uritic-host.main.moveArgs` - 5 calls

## System Interactions

How components interact:

```mermaid
graph TD
    handleUriCall --> method
    handleUriCall --> send
    handleUriCall --> in
    handleUriCall --> deserializeJson
    handleUriCall --> arg
    main --> String
    main --> getenvDefault
    main --> Getenv
    main --> Bool
    main --> Int64
    connect --> Promise
    connect --> WebSocket
    connect --> encString
    connect --> concat
    connect --> Uint8Array
    main --> ArgumentParser
    main --> add_argument
    main --> parse_args
    handleCall --> func
    handleCall --> WriteHeader
    handleCall --> writeJSON
    handleCall --> errResp
    handleCall --> Close
    handleCall --> NewDecoder
    connectMqtt --> Error
    connectMqtt --> mqttTopics
    connectMqtt --> random
    connectMqtt --> toString
    connectMqtt --> slice
    mqtt_event --> snprintf
```

## Reverse Engineering Guidelines

1. **Entry Points**: Start analysis from the entry points listed above
2. **Core Logic**: Focus on classes with many methods
3. **Data Flow**: Follow data transformation functions
4. **Process Flows**: Use the flow diagrams for execution paths
5. **API Surface**: Public API functions reveal the interface

## Context for LLM

Maintain the identified architectural patterns and public API surface when suggesting changes.