#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DIST="$ROOT/dist"
mkdir -p "$DIST"

if ! command -v pio >/dev/null 2>&1; then
  echo "PlatformIO not found. Install: python3 -m pip install platformio" >&2
  exit 127
fi

cd "$ROOT/esp32"
pio run

cp .pio/build/esp32dev/firmware.bin "$DIST/uritic-esp32-firmware.bin"
cp .pio/build/esp32dev/bootloader.bin "$DIST/uritic-esp32-bootloader.bin"
cp .pio/build/esp32dev/partitions.bin "$DIST/uritic-esp32-partitions.bin"

(
  cd "$DIST"
  sha256sum uritic-esp32-firmware.bin uritic-esp32-bootloader.bin uritic-esp32-partitions.bin > SHA256SUMS.esp32
)

echo "==> ESP32 firmware ready in $DIST"
