#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DIST="$ROOT/dist"
mkdir -p "$DIST"
cd "$ROOT/src/host"

echo "==> Building host binaries from src/host"

build() {
  local goos="$1" goarch="$2" goarm="${3:-}" out="$4"
  echo "  - $out"
  if [[ -n "$goarm" ]]; then
    GOOS="$goos" GOARCH="$goarch" GOARM="$goarm" CGO_ENABLED=0 go build -p 1 -trimpath -ldflags "-s -w" -o "$DIST/$out" ./cmd/uritic-host
  else
    GOOS="$goos" GOARCH="$goarch" CGO_ENABLED=0 go build -p 1 -trimpath -ldflags "-s -w" -o "$DIST/$out" ./cmd/uritic-host
  fi
}

build linux amd64 "" uritic-host-linux-amd64
build linux arm 7 uritic-host-rpi3-armv7
build linux arm64 "" uritic-host-rpi3-arm64
build windows amd64 "" uritic-host-windows-amd64.exe

(
  cd "$DIST"
  sha256sum uritic-host-linux-amd64 uritic-host-rpi3-armv7 uritic-host-rpi3-arm64 uritic-host-windows-amd64.exe > SHA256SUMS.host
)

echo "==> Host binaries ready in $DIST"
