#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
docker compose exec uritic-pc sh -lc 'echo "USB devices:"; lsusb || true; echo; echo "ticcmd --list:"; ticcmd --list || true'
