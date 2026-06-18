#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PROJECT="$ROOT/src/firmware/esp32p4-usb-http-mqtt"
cd "$PROJECT"
idf.py set-target esp32p4
idf.py build
mkdir -p "$ROOT/dist"
cp build/uritic_esp32p4_usb.bin "$ROOT/dist/uritic-esp32p4-usb-http-mqtt-firmware.bin"
cp build/bootloader/bootloader.bin "$ROOT/dist/uritic-esp32p4-usb-http-mqtt-bootloader.bin"
cp build/partition_table/partition-table.bin "$ROOT/dist/uritic-esp32p4-usb-http-mqtt-partitions.bin"
(
  cd "$ROOT/dist"
  sha256sum uritic-esp32p4-usb-http-mqtt-firmware.bin uritic-esp32p4-usb-http-mqtt-bootloader.bin uritic-esp32p4-usb-http-mqtt-partitions.bin > SHA256SUMS.esp32p4
)
