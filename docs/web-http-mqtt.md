# Web panel + HTTP/MQTT transport

Źródło panelu jest w `src/web/`. Panel wysyła tę samą kopertę URI przez:

- HTTP: `POST http://TARGET:8791/uri/call`
- MQTT: publish do `<base>/call/<request-id>` i subscribe na `<base>/response/<request-id>`

Domyślny JSON:

```json
{
  "uri": "stepper://tic-t249/axis/x/command/move-relative",
  "payload": {"steps": 100, "speed_sps": 200},
  "context": {"approved": true, "dry_run": true, "environment": "mock"}
}
```

## RPi3 / Linux / Windows HTTP + MQTT

Uruchom broker z WebSocket:

```bash
mosquitto -c mqtt/mosquitto-websocket.conf
```

RPi3:

```bash
./scripts/run-rpi3-http-mqtt.sh
```

Linux PC:

```bash
./scripts/run-linux-http-mqtt.sh
```

Windows:

```powershell
.\scripts\run-windows-http-mqtt.ps1
```

Panel:

```text
http://rpi3.local:8791/
http://127.0.0.1:8791/
```

Przeglądarka rozmawia z brokerem po WebSocket:

```text
ws://rpi3.local:9001/mqtt
```

Runtime hosta/firmware rozmawia z brokerem po natywnym MQTT/TCP:

```text
tcp://127.0.0.1:1883
tcp://rpi3.local:1883
```

## ESP32 I²C HTTP + MQTT

Firmware: `src/firmware/esp32-i2c-http-mqtt`.

HTTP:

```text
POST http://esp32-tic.local:8791/uri/call
```

MQTT:

```text
subscribe: uritic/tic-t249/call/+
publish:   uritic/tic-t249/response/<request-id>
```

## ESP32-P4 USB HTTP + MQTT

Firmware: `src/firmware/esp32p4-usb-http-mqtt`.

To wariant najbliższy RPi3, bo fizycznie steruje Tic T249 przez USB, ale używa ESP-IDF USB Host i vendor-defined control transfers zamiast `ticcmd`.

```bash
./scripts/build-esp32p4-usb.sh
```

## Browser note

Browser nie otwiera surowego MQTT/TCP. MQTT z HTML/JS wymaga listenera WebSocket w brokerze, np. Mosquitto `listener 9001` + `protocol websockets`.

## Docker PC profile

Docker PC adds a complete local infrastructure around the same web panel:

```text
web     -> nginx static website on http://127.0.0.1:8080/
uritic  -> HTTP URI bridge on http://127.0.0.1:8791/uri/call
mqtt    -> MQTT/TCP :1883 + MQTT WebSocket :9001
usb     -> /dev/bus/usb mounted into uritic-pc for ticcmd
```

Run:

```bash
cp .env.example .env
./scripts/docker-up.sh
```

The website can call either:

```text
http://127.0.0.1:8080/uri/call  # same-origin nginx proxy
http://127.0.0.1:8791/uri/call  # direct backend
```

or MQTT over WebSocket:

```text
ws://127.0.0.1:9001/mqtt
```
