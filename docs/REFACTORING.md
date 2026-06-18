# Plan refaktoryzacji — URI Router / markpact-pololu

Status na 2026-06-18. Powiązany model: [`URI-ROUTER.md`](URI-ROUTER.md).

## Cel

Jeden logiczny **UriRouter** (semantyka URI + policy + resolver), wiele adapterów transportowych i runtime'ów (ESP32 → cloud), bez jednego „Traefika dla wszystkiego”.

## Fazy

### Faza 0 — Fundament (✅)

| Zadanie | Artefakt |
|---------|----------|
| Kontrakt Markpact external `runtime://resolver` | `markpacts/pololu-tic-t249.stepper.markpact.md` |
| Resolver uricore (HTTP delegate) | `profiles/urisys.runtime.*.yaml` |
| Hybrid flow PC + ESP32 | `tic-t249-hybrid-pc-esp32` |
| machine-cycle → Pololu resolver | `markpact-contracts/.../urisys.runtime.machine-cycle-pololu.yaml` |
| Docker registry labels | `docker-compose.yml` |
| Dokumentacja UriRouter | `docs/URI-ROUTER.md` |

### Faza 1 — Spójność schematów (✅)

| Zadanie | Artefakt |
|---------|----------|
| targets → resolver generator | `scripts/generate-urisys-runtime.py` + `make resolver` |
| `resolver_path` względem config | `urisys/managers/markpact_run.py` |
| Bez fałszywego MQTT bridge w resolverze | generated HTTP-only dla urisys |
| Payload schema stepper | `profiles/stepper.payload.schema.yaml` |
| UriTransportBinding | `markpact-contracts/.../uri-transport-binding.stepper.yaml` |
| CI drift + smoke | `.github/workflows/ci.yml`, `make ci` |

### Faza 2 — Transporty (🔄 w toku)

| Zadanie | Status | Artefakt |
|---------|--------|----------|
| MQTT canonical `tellmesh/…` | ✅ | `targets.yaml`, `uritic-host` dual-base |
| Natywny MQTT w `uri_control.transport` | ✅ | `uricore` (broker + paho-mqtt) |
| Resolver MQTT PC | ✅ | `urisys.runtime.mqtt-pc.yaml` (generated) |
| `request_id` / `trace_id` / `deadline_ms` | ✅ | `uri_control/envelope.py`, `uritic-host` |
| NATS / Zenoh / serial | 📋 | Faza 3+ |

### Faza 3 — Router docelowy (🔄 częściowo)

| Zadanie | Status | Artefakt |
|---------|--------|----------|
| `targets.profiles` + `context.runtime_profile` | ✅ | `uricore/resolver.py`, hybrid resolver |
| Centralna `policy.operations` | 📋 | nadal w handlerach + device_profile |
| `urirouter-embedded` / `uri_routes.h` | 📋 | marksync |
| Cloud registry + audit | 📋 | urisys-node |

### Faza 4 — Kontrakty cross-pack (📋)

| Zadanie | Opis |
|---------|------|
| Payload `direction` vs `accel_sps2` | schema gotowa; normalizacja w handlerach — TODO |
| machine-cycle bez zmian flow | resolver `machine-cycle-pololu` ✅ |
| CI docker-smoke z hardware | opcjonalny job z USB — TODO |

## Komendy

```bash
make resolver          # generuj urisys.runtime.*.yaml
make resolver-check    # CI drift guard
make ci                # pełny lokalny CI

export TELLMESH_ROOT=~/github/tellmesh
./scripts/run-urisys-flow.sh tic-t249-hybrid-pc-esp32

# MQTT delegate (wymaga działającego brokera + uritic-host)
export URISYS_RESOLVER_CONFIG=$PWD/profiles/urisys.runtime.mqtt-pc.yaml
urisys markpact run markpacts/pololu-tic-t249.stepper.markpact.md#tic-t249-smoke \
  --config profiles/edge.config.yaml --approve --dry-run --force

# runtime_profile overlay (bez zmiany authority URI)
# context: { "runtime_profile": "esp32-i2c-http-mqtt", ... }
```

## Metryki

| Metryka | Stan |
|---------|------|
| Formatów resolvera | 1 źródło (`targets.yaml`) + generator |
| Transportów urisys | http, mqtt-native, mqtt-bridge |
| Topic MQTT | canonical + legacy |
| CI | GitHub Actions + `make ci` |
