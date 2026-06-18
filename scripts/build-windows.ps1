$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$Dist = Join-Path $Root "dist"
New-Item -ItemType Directory -Force -Path $Dist | Out-Null
Push-Location (Join-Path $Root "src\host")
try {
  $env:CGO_ENABLED="0"
  $env:GOOS="windows"; $env:GOARCH="amd64"
  go build -trimpath -ldflags "-s -w" -o (Join-Path $Dist "uritic-host-windows-amd64.exe") ./cmd/uritic-host
  $env:GOOS="linux"; $env:GOARCH="amd64"; Remove-Item Env:GOARM -ErrorAction SilentlyContinue
  go build -trimpath -ldflags "-s -w" -o (Join-Path $Dist "uritic-host-linux-amd64") ./cmd/uritic-host
  $env:GOOS="linux"; $env:GOARCH="arm"; $env:GOARM="7"
  go build -trimpath -ldflags "-s -w" -o (Join-Path $Dist "uritic-host-rpi3-armv7") ./cmd/uritic-host
  $env:GOOS="linux"; $env:GOARCH="arm64"; Remove-Item Env:GOARM -ErrorAction SilentlyContinue
  go build -trimpath -ldflags "-s -w" -o (Join-Path $Dist "uritic-host-rpi3-arm64") ./cmd/uritic-host
}
finally {
  Pop-Location
}
Write-Host "Host binaries ready in $Dist"
