# Markpact Pololu Tic T249 Stepper Runtime Example

Kompletny przykład pokazujący, jak jeden kontrakt URI/Markpact steruje tym samym procesem na różnych platformach i transportach.

Kod źródłowy jest w `src/`:

```text
src/
├── host/                                  # Go host bridge: Docker/RPi3/Linux/Windows, USB przez ticcmd
├── web/                                   # statyczny panel HTML/JS
└── firmware/
    ├── esp32-i2c-http-mqtt/               # ESP32: HTTP/MQTT -> I²C -> Tic T249
    └── esp32p4-usb-http-mqtt/             # ESP32-P4: HTTP/MQTT -> USB Host -> Tic T249
```

Ten sam envelope działa przez HTTP i MQTT:

```json
{
  "uri": "stepper://tic-t249/axis/x/command/move-relative",
  "payload": {"steps": 100, "speed_sps": 200},
  "context": {"approved": true, "dry_run": true, "environment": "mock"}
}
```

## Platformy

- **ESP32**: firmware Arduino/PlatformIO, HTTP `/uri/call`, MQTT/TCP, sterowanie Tic T249 przez I²C.
- **ESP32-P4**: firmware ESP-IDF, HTTP `/uri/call`, MQTT/TCP, sterowanie Tic T249 przez natywny USB Host.
- **RPi3**: binarka Go `uritic-host-rpi3-armv7` lub `arm64`, HTTP/MQTT, USB przez `ticcmd`.
- **PC Linux**: binarka Go Linux amd64, HTTP/MQTT, USB przez `ticcmd`.
- **Docker PC**: `docker-compose.yml`: `uritic-pc` + `web` + `mqtt`, USB przez `/dev/bus/usb` + `ticcmd`.
- **PC Windows**: binarka Go Windows amd64, HTTP/MQTT, USB przez `ticcmd.exe`.
- **Web UI**: `src/web`, bez backendu JS; wysyła bezpośrednio `fetch()` albo MQTT over WebSocket.

## Kontrakt

```text
markpacts/pololu-tic-t249.stepper.markpact.md
```

Główne URI:

```text
stepper://{device}/axis/{axis}/query/status
stepper://{device}/axis/{axis}/command/enable
stepper://{device}/axis/{axis}/command/disable
stepper://{device}/axis/{axis}/command/stop
stepper://{device}/axis/{axis}/command/home
stepper://{device}/axis/{axis}/command/move-relative
stepper://{device}/axis/{axis}/command/move-absolute
```


## Docker PC runtime: website + HTTP URI + MQTT WS + USB Tic

```bash
cp .env.example .env
./scripts/docker-up.sh
```

Po starcie:

```text
Website:      http://127.0.0.1:8080/
HTTP URI:     http://127.0.0.1:8791/uri/call
Routes:       http://127.0.0.1:8791/uri/routes
Contract:     http://127.0.0.1:8791/.well-known/markpact
MQTT TCP:     mqtt://127.0.0.1:1883
MQTT WS:      ws://127.0.0.1:9001/mqtt
```

Smoke testy:

```bash
./scripts/docker-smoke-http.sh
./scripts/docker-smoke-mqtt.sh
./scripts/docker-tic-list.sh
```

Compose dokumentuje kontrakt URI przez `x-uri-contract` oraz labelki `org.markpact.*`. Dockerfile też ma labelki `org.markpact.uri.*`, więc obraz sam niesie informację, jakie URI obsługuje. Szczegóły: `docs/docker-pc-usb-runtime.md`.

## Budowanie hosta RPi3/Linux/Windows

```bash
./scripts/build-host.sh
```

Wyniki:

```text
dist/uritic-host-linux-amd64
dist/uritic-host-rpi3-armv7
dist/uritic-host-rpi3-arm64
dist/uritic-host-windows-amd64.exe
```

## Uruchomienie RPi3/Linux/Windows HTTP + MQTT

Broker z WebSocket dla przeglądarki:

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

## Budowanie ESP32 I²C

```bash
cp src/firmware/esp32-i2c-http-mqtt/include/secrets.example.h    src/firmware/esp32-i2c-http-mqtt/include/secrets.h
# edytuj Wi-Fi/MQTT w secrets.h
./scripts/build-esp32.sh
```

Flash:

```bash
./scripts/flash-esp32.sh
```

## Budowanie ESP32-P4 USB

```bash
. $HOME/esp/esp-idf/export.sh
idf.py --version
./scripts/build-esp32p4-usb.sh
```

ESP32-P4 example używa `protocol_examples_common`; ustaw sieć w `idf.py menuconfig` zależnie od boardu, zwykle Ethernet albo zewnętrzny moduł Wi-Fi.

## Wywołanie HTTP

```bash
curl -s http://127.0.0.1:8791/uri/call   -H 'Content-Type: application/json'   -d '{
    "uri":"stepper://tic-t249/axis/x/command/move-relative",
    "payload":{"steps":100,"speed_sps":200},
    "context":{"approved":true,"dry_run":true,"environment":"mock"}
  }' | jq .
```

## Wywołanie MQTT

Panel publikuje na:

```text
uritic/tic-t249/call/browser
```

a runtime odpowiada na:

```text
uritic/tic-t249/response/browser
```

## Orchestracja urisys (PC + ESP32)

Dokumentacja: [`docs/URI-ROUTER.md`](docs/URI-ROUTER.md) · plan: [`docs/REFACTORING.md`](docs/REFACTORING.md) · mesh: [`urisys/docs/MESH.md`](https://github.com/tellmesh/urisys/blob/main/docs/MESH.md).

```bash
make resolver   # profiles/targets.yaml → profiles/urisys.runtime.*.yaml
```

Resolvery ładowane przez [`uriresolver`](https://github.com/tellmesh/uriresolver) (`uri_resolver`), orchestracja przez [`urisys`](https://github.com/tellmesh/urisys):

```text
profiles/urisys.runtime.hybrid.yaml
profiles/urisys.runtime.pc-only.yaml
profiles/urisys.runtime.esp32-only.yaml
profiles/edge.config.yaml          # resolver_path względem profiles/
```

```bash
export TELLMESH_ROOT=~/github/tellmesh
pip install -e $TELLMESH_ROOT/uriresolver -e $TELLMESH_ROOT/uricore
./scripts/run-urisys-flow.sh tic-t249-safe-relative-move
./scripts/run-urisys-flow.sh tic-t249-hybrid-pc-esp32
make integration-test
```

MQTT canonical: `tellmesh/tic-t249` (legacy `uritic/tic-t249` nadal obsługiwany przez `uritic-host`).

Przykłady w `markpact-contracts/packs/examples/`: `uri-transport-binding.stepper.yaml`, `urisys.runtime.pololu-hybrid.yaml`.

## Bezpieczeństwo

- Komendy mutujące wymagają `context.approved: true`.
- `dry_run: true` nigdy nie wysyła komend ruchu do silnika.
- `steps` są mikro-krokami Tic.
- Host USB używa `exec.Command` z listą argumentów, bez shella.
- Nie ustawiaj prądu większego niż pozwala silnik i chłodzenie.

## Ekosystem TellMesh

Orchestrator: **[urisys](https://github.com/tellmesh/urisys)** · Mapa: **[MESH.md](https://github.com/tellmesh/urisys/blob/main/docs/MESH.md)** · Model: **[ECOSYSTEM.md](https://github.com/tellmesh/urisys/blob/main/docs/ECOSYSTEM.md)**

| Pole | Wartość |
|------|---------|
| **Warstwa** | Device reference (Pololu Tic T249) |
| **Scheme** | `stepper://` |
| **Orchestrator** | [urisys](https://github.com/tellmesh/urisys) |
| **Router** | [uriresolver](https://github.com/tellmesh/uriresolver) + `profiles/urisys.runtime.*.yaml` |
| **Runtime** | `uritic-host` (Go), ESP32 firmware |

Runtime edge: **`uri_control.edge`** w pakiecie **`uricontrol`** (legacy PyPI `uricore` / `urisysedge` usunięty 2026-06).
Resolver intencji: **`uriresolver`** (`uri_resolver`) + transport w **`uritransport`**; policy gate: **`uriguard`** (`uri_guard`).

<!-- end-ecosystem -->
