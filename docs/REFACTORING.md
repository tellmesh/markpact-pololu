# Plan refaktoryzacji — URI Router / markpact-pololu

Status na 2026-06-18. Powiązany model: [`URI-ROUTER.md`](URI-ROUTER.md).

## Cel

Jeden logiczny **UriRouter** (semantyka URI + policy + resolver), wiele adapterów transportowych i runtime'ów (ESP32 → cloud), bez jednego „Traefika dla wszystkiego”.

## Fazy

### Faza 0 — Fundament (✅ zrobione)

| Zadanie | Status | Artefakt |
|---------|--------|----------|
| Kontrakt Markpact external `runtime://resolver` | ✅ | `markpacts/pololu-tic-t249.stepper.markpact.md` |
| Resolver uricore (HTTP delegate) | ✅ | `profiles/urisys.runtime.*.yaml` |
| Hybrid flow PC + ESP32 | ✅ | `tic-t249-hybrid-pc-esp32` |
| machine-cycle → Pololu resolver | ✅ | `markpact-contracts/.../urisys.runtime.machine-cycle-pololu.yaml` |
| Docker registry labels | ✅ | `docker-compose.yml` `org.markpact.*` |
| Dokumentacja UriRouter | ✅ | `docs/URI-ROUTER.md` |

### Faza 1 — Spójność schematów (🔄 w toku)

| Zadanie | Status | Akcja |
|---------|--------|-------|
| Jeden source of truth targets → resolver | 🔄 | `scripts/generate-urisys-runtime.py` + `make resolver` |
| `resolver_path` względem pliku config | 🔄 | patch `urisys/managers/markpact_run.py` |
| Usunąć fałszywy MQTT bridge w hybrid resolver | 🔄 | tylko `transport: http` w urisys; MQTT natywny na edge |
| Payload schema `stepper.move_*` | 🔄 | `profiles/stepper.payload.schema.yaml` |
| Dokument UriTransportBinding | 🔄 | `markpact-contracts/.../uri-transport-binding.stepper.yaml` |

### Faza 2 — Transporty (📋 plan)

| Zadanie | Priorytet | Uwagi |
|---------|-----------|-------|
| MQTT canonical `tellmesh/{target}/…` | P1 | default; legacy `uritic/…` w edge |
| Natywny MQTT w `uri_control.transport` | P1 | dziś tylko HTTP bridge w urisys |
| `request_id` / `reply_to` w HTTP kopercie | P2 | jak w uritic-host MQTT |
| `trace_id`, `deadline_ms` | P2 | propagacja w context |
| NATS request/reply adapter | P3 | cloud ↔ edge |
| Zenoh query adapter | P3 | robotics / constrained |
| serial/USB framed RPC | P3 | MCU bez IP |

### Faza 3 — Router docelowy (📋 plan)

| Zadanie | Opis |
|---------|------|
| `targets.<id>.profiles.<name>` | wybór profilu przez `context.runtime_profile` |
| Centralna tabela `policy.operations` | max_steps, max_speed poza handlerami |
| `urirouter-embedded` | marksync → `uri_routes.h` na ESP32 |
| Cloud registry + audit | poza tym repo; urisys-node + marksync |

### Faza 4 — Kontrakty cross-pack (📋 plan)

| Zadanie | Opis |
|---------|------|
| Ujednolicić `stepper.move_relative` payload | `direction` vs `accel_sps2` — schema wspólna |
| `machine-cycle-process` bez zmian flow | tylko resolver + payload alias |
| CI: `urisys markpact test` + docker-smoke | pipeline w GitHub Actions |

## Zasady refaktoryzacji

1. **Nie łamać wire ABI** — `POST /uri/call` bez zmian; nowe pola opcjonalne.
2. **Legacy MQTT** — subskrypcja `uritic/tic-t249` do wycofania w 0.4.0; canonical `tellmesh/tic-t249`.
3. **Dwa pliki profiles** — `targets.yaml` (ops) vs `urisys.runtime.*.yaml` (urisys); generator łączy.
4. **Markpact na MCU** — tylko generated tables, nie pełny parser Markdown.

## Komendy wdrożeniowe

```bash
# Regeneruj resolvery z targets.yaml
make resolver

# Walidacja kontraktu
export TELLMESH_ROOT=~/github/tellmesh
cd ~/github/tellmesh/urisys && source .venv/bin/activate
urisys markpact validate markpacts/pololu-tic-t249.stepper.markpact.md
urisys markpact test markpacts/pololu-tic-t249.stepper.markpact.md

# Flow z resolverem (ścieżka względem profiles/edge.config.yaml)
cd ~/github/tellmesh/markpact-pololu
./scripts/run-urisys-flow.sh tic-t249-hybrid-pc-esp32
```

## Metryki „gotowości”

| Metryka | Teraz | Cel Faza 2 |
|---------|-------|------------|
| Formatów resolvera | 2 | 1 (+ generator) |
| Transportów w urisys delegate | http, mqtt-bridge | + mqtt-native |
| Topic MQTT | dual (legacy+canonical) | canonical only |
| Payload schema stepper | ad hoc | 1 YAML schema |
| Dokument binding | draft | tellmesh.io/v1 |
