# Docker infrastructure

Files:

- `docker/pc/Dockerfile` — builds the PC USB runtime image with `uritic-host`, web assets and Pololu `ticcmd`.
- `docker/mosquitto/mosquitto.conf` — MQTT/TCP on 1883 and MQTT over WebSocket on 9001.
- `docker/web/nginx.conf` — static website and same-origin `/uri/*` proxy to `uritic-pc`.
- `docker-compose.yml` — full local infrastructure.
- `docker-compose.usbip.yml` — optional Docker Desktop USB/IP helper template.

The Compose file is also documentation: `x-uri-contract` and service labels expose
the URI contract in a way orchestration tools can inspect.
