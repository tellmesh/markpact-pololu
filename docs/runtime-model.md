# Runtime model

Flow i Markpact nie wiedzą, czy runtime to ESP32, ESP32-P4, RPi3, Windows czy Linux.
Wspólny kontrakt to URI call envelope:

```json
{
  "uri": "stepper://tic-t249/axis/x/command/move-relative",
  "payload": {"steps": 100, "speed_sps": 200},
  "context": {"approved": true, "dry_run": true, "environment": "mock"}
}
```

Materializacja:

```text
src/web
  HTML/JS -> HTTP fetch albo MQTT over WebSocket

src/firmware/esp32-i2c-http-mqtt
  HTTP/MQTT -> Pololu Tic Arduino library -> I²C -> Tic T249

src/firmware/esp32p4-usb-http-mqtt
  HTTP/MQTT -> ESP-IDF USB Host -> USB control transfers -> Tic T249

src/host
  HTTP/MQTT -> Go binary -> ticcmd -> USB -> Tic T249
```
