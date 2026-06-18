# URI Router — model TellMesh

Ten dokument opisuje **logiczny router URI** (UriRouter) używany w `markpact-pololu` i orchestrowany przez `urisys`.

## Zasada

```text
UriRouter nie routuje pakietów.
UriRouter routuje intencje.
```

Intencja = `operation` z capability URI, np. `stepper.move_relative`, `screen.frame`.

## Warstwy

```text
Markpact          → CO (capability, flow, policy w kontrakcie)
urisys            → wykonanie, approval, flow runner, events
UriRouter         → resolve URI → target → transport → runtime
Transport         → HTTP, MQTT, (przyszłość: NATS, Zenoh, serial…)
Runtime           → uritic-host, ESP32 firmware, Python pack
Ingress (opcja)   → nginx / Traefik — tylko TLS i reverse proxy
```

Traefik/Envoy **nie** zastępują UriRouter. Routują ruch sieciowy, nie semantykę `stepper://…`.

## Jedna koperta

```json
{
  "uri": "stepper://tic-t249/axis/x/command/move-relative",
  "payload": {"steps": 100, "speed_sps": 200, "accel_sps2": 100},
  "context": {
    "approved": true,
    "dry_run": true,
    "environment": "mock",
    "request_id": "lab-01",
    "trace_id": "01H…",
    "deadline_ms": 5000
  }
}
```

| Pole | HTTP | MQTT (canonical) | Status |
|------|------|------------------|--------|
| `uri`, `payload`, `context` | wymagane | wymagane | ✅ |
| `request_id`, `reply_to` | opcjonalne | zalecane | ✅ MQTT |
| `trace_id`, `deadline_ms` | opcjonalne | opcjonalne | 📋 plan |

Spec transportów: [`markpact-contracts/.../uri-transport-binding.stepper.yaml`](https://github.com/tellmesh/markpact-contracts/blob/main/packs/examples/uri-transport-binding.stepper.yaml)

## Cztery tabele routera

| Tabela | Źródło w tym repo | Loader |
|--------|-------------------|--------|
| **Routes** | `markpacts/pololu-tic-t249.stepper.markpact.md` | urisys manifest |
| **Targets** | `profiles/urisys.runtime.*.yaml` | `URISYS_RESOLVER_CONFIG` / `edge.config.yaml` |
| **Policy** | Markpact `policy` + `runtime.device_profile` | `Runtime.call` |
| **Transports** | binding spec + `adapter` w Markpact | `uri_control.transport` |

Wybór profilu runtime bez zmiany authority URI:

```yaml
context:
  runtime_profile: esp32-i2c-http-mqtt
```

Resolver `tic-t249.profiles` (w hybrid) + `runtime_profile` w `uricore/resolver.py`.

`profiles/targets.yaml` opisuje **deployment** (profile sprzętowe, piny, Docker).  
`profiles/urisys.runtime.*.yaml` to **resolver uricore** — generuj z targets:

```bash
make resolver   # → profiles/urisys.runtime.{pc-only,esp32-only,hybrid}.yaml
```

## Przepływ wywołania

```text
flow / CLI / HTTP client
  → POST /uri/call {uri, payload, context}
  → resolve_uri(authority)     # tic-t249 → target profile
  → delegate_transport_call    # http | mqtt (urisys) | local
  → edge runtime               # uritic-host / ESP32
  → driver                     # ticcmd / I²C / USB
```

## Skala

| Poziom | Runtime | Markpact |
|--------|---------|----------|
| ESP32 | mini router + driver | źródło generacji, nie runtime na MCU |
| Edge (RPi/PC) | uritic-host, urisys-node | resolver YAML |
| Docker | compose + labels `org.markpact.*` | mount `markpacts/` |
| Cloud | urisys orchestrator + bridge | registry, audit (roadmap) |

## Powiązane

- [`runtime-model.md`](runtime-model.md) — mapowanie src/ → transport → driver
- [`REFACTORING.md`](REFACTORING.md) — plan refaktoryzacji i status
- [`../profiles/`](../profiles/) — resolver i targets
- `urisys/docs/PROCESS-ARCHITECTURE.md` — proces vs resolver vs marksync
