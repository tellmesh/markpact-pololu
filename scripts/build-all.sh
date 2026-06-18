#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
"$ROOT/scripts/build-host.sh"
if command -v pio >/dev/null 2>&1; then
  "$ROOT/scripts/build-esp32.sh"
else
  echo "==> Skipping ESP32 firmware: PlatformIO not installed."
fi
if command -v idf.py >/dev/null 2>&1; then
  "$ROOT/scripts/build-esp32p4-usb.sh"
else
  echo "==> Skipping ESP32-P4 firmware: ESP-IDF/idf.py not installed."
fi
