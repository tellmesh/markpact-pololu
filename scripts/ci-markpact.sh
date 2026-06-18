#!/usr/bin/env bash
# Local CI parity with .github/workflows/ci.yml
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

echo "== resolver drift =="
make resolver-check

echo "== build uritic-host =="
(cd src/host && go build -o /dev/null ./cmd/uritic-host/)

echo "== smoke host mock =="
./scripts/smoke-host-mock.sh

if command -v urisys >/dev/null; then
  echo "== markpact validate/test =="
  urisys markpact validate markpacts/pololu-tic-t249.stepper.markpact.md
  urisys markpact test markpacts/pololu-tic-t249.stepper.markpact.md
else
  echo "urisys not in PATH — skip markpact validate/test"
fi

echo "OK"
