# UriTic web UI

Statyczny panel HTML/JS. Wysyła dokładnie tę samą kopertę URI do ESP32, ESP32-P4, RPi3 albo PC:

```json
{
  "uri": "stepper://tic-t249/axis/x/command/move-relative",
  "payload": {"steps": 100, "speed_sps": 200},
  "context": {"approved": true, "dry_run": true, "environment": "mock"}
}
```

Transporty:

- HTTP: `POST http://TARGET:8791/uri/call`
- MQTT over WebSocket: publish `<base>/call/<request-id>`, subscribe `<base>/response/<request-id>`

Browser nie potrafi używać surowego MQTT/TCP, dlatego broker musi mieć listener WebSocket, np. Mosquitto `listener 9001` + `protocol websockets`.
