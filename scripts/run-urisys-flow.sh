#!/usr/bin/env bash
# Orchestracja flow z urisys + resolver (PC / ESP32 / hybrid).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
URISYS_ROOT="${TELLMESH_ROOT:-$HOME/github/tellmesh}/urisys"
MARKPACT="$ROOT/markpacts/pololu-tic-t249.stepper.markpact.md"
FLOW="${1:-tic-t249-safe-relative-move}"
RESOLVER="${URISYS_RESOLVER_CONFIG:-$ROOT/profiles/urisys.runtime.hybrid.yaml}"
CONFIG="${URISYS_EDGE_CONFIG:-$ROOT/profiles/edge.config.yaml}"

if [[ ! -d "$URISYS_ROOT/.venv" ]]; then
  echo "Brak venv urisys: cd $URISYS_ROOT && uv sync" >&2
  exit 1
fi

# shellcheck disable=SC1091
source "$URISYS_ROOT/.venv/bin/activate"
export TELLMESH_ROOT="${TELLMESH_ROOT:-$HOME/github/tellmesh}"
export URISYS_RESOLVER_CONFIG="$RESOLVER"

EXTRA=()
if [[ "${2:-}" == "--real" ]]; then
  EXTRA+=(--no-dry-run)
else
  EXTRA+=(--dry-run)
fi

cd "$URISYS_ROOT"
urisys markpact validate "$MARKPACT"
urisys markpact run "$MARKPACT#$FLOW" \
  --config "$CONFIG" \
  --as flow \
  --approve \
  "${EXTRA[@]}"
