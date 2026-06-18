# Source layout

Kod źródłowy jest pod `src/`:

```text
src/
├── host/                                  # Go: RPi3/Linux/Windows bridge, HTTP + MQTT + ticcmd USB
├── web/                                   # HTML/JS panel, HTTP fetch + MQTT over WebSocket
└── firmware/
    ├── esp32-i2c-http-mqtt/               # Arduino/PlatformIO: HTTP + MQTT + I²C
    └── esp32p4-usb-http-mqtt/             # ESP-IDF: HTTP + MQTT + native USB Host
```

`dist/` zawiera artefakty wygenerowane z `src/`.
