# Markpact Pololu Tic T249 Stepper Runtime Example

Kompletny przykład pokazujący, jak jeden kontrakt URI/Markpact może sterować tym samym procesem na różnych platformach:

- **ESP32**: firmware Arduino/PlatformIO, transport HTTP `/uri/call`, fizycznie steruje Tic T249 przez I²C.
- **RPi3**: binarka Go `uritic-host` na Linux ARM, transport HTTP `/uri/call`, fizycznie steruje Tic T249 po USB przez `ticcmd`.
- **PC Linux**: binarka Go Linux amd64, USB przez `ticcmd`.
- **PC Windows**: binarka Go Windows amd64, USB przez `ticcmd.exe`.

Warstwa flow nie zna transportu ani języka. Każdy runtime dostaje ten sam envelope:

```json
{
  "uri": "stepper://tic-t249/axis/x/command/move-relative",
  "payload": {"steps": 100, "speed_sps": 200},
  "context": {"approved": true, "dry_run": true, "environment": "mock"}
}
```

## Kontrakt

Główny kontrakt:

```text
markpacts/pololu-tic-t249.stepper.markpact.md
```

Główne URI:

```text
stepper://{device}/axis/{axis}/query/status
stepper://{device}/axis/{axis}/command/enable
stepper://{device}/axis/{axis}/command/disable
stepper://{device}/axis/{axis}/command/stop
stepper://{device}/axis/{axis}/command/home
stepper://{device}/axis/{axis}/command/move-relative
stepper://{device}/axis/{axis}/command/move-absolute
```

## Budowanie binarek hosta

Wymaga Go 1.22+.

```bash
./scripts/build-host.sh
```

Wyniki:

```text
dist/uritic-host-linux-amd64
dist/uritic-host-rpi3-armv7
dist/uritic-host-rpi3-arm64
dist/uritic-host-windows-amd64.exe
```

## Budowanie firmware ESP32

Wymaga PlatformIO.

```bash
./scripts/build-esp32.sh
```

Wyniki:

```text
dist/uritic-esp32-firmware.bin
dist/uritic-esp32-bootloader.bin
dist/uritic-esp32-partitions.bin
```

Flash:

```bash
cd esp32
pio run -t upload
```

## Uruchomienie hosta USB

Najpierw zainstaluj Pololu Tic software, żeby dostępne było `ticcmd`.

Linux/RPi:

```bash
export TIC_SERIAL=00123456   # opcjonalnie, gdy podłączonych jest kilka Tic
./dist/uritic-host-linux-amd64 --listen :8791
```

Windows PowerShell:

```powershell
$env:TIC_SERIAL="00123456"
.\dist\uritic-host-windows-amd64.exe --listen :8791
```

Status:

```bash
curl -s http://127.0.0.1:8791/uri/call \
  -H 'Content-Type: application/json' \
  -d '{
    "uri":"stepper://tic-t249/axis/x/query/status",
    "payload":{},
    "context":{"environment":"real"}
  }' | jq .
```

Dry-run ruchu:

```bash
curl -s http://127.0.0.1:8791/uri/call \
  -H 'Content-Type: application/json' \
  -d '{
    "uri":"stepper://tic-t249/axis/x/command/move-relative",
    "payload":{"steps":100,"speed_sps":200},
    "context":{"approved":true,"dry_run":true,"environment":"real"}
  }' | jq .
```

Realny ruch:

```bash
curl -s http://127.0.0.1:8791/uri/call \
  -H 'Content-Type: application/json' \
  -d '{
    "uri":"stepper://tic-t249/axis/x/command/move-relative",
    "payload":{"steps":100,"speed_sps":200},
    "context":{"approved":true,"dry_run":false,"environment":"real"}
  }' | jq .
```

## ESP32 po I²C

Połączenia minimalne:

```text
ESP32 GND  -> Tic GND
ESP32 SDA  -> Tic SDA/AN
ESP32 SCL  -> Tic SCL
```

Domyślnie przykład używa:

```text
SDA = GPIO 21
SCL = GPIO 22
I²C address = 14
```

Skonfiguruj Tic Control Center:

```text
Control mode: Serial / I²C / USB
Device number: 14
```

W `esp32/include/secrets.h` wpisz Wi-Fi albo zostaw puste, wtedy firmware tworzy AP `uritic-esp32`.

## Ważne bezpieczeństwo

- Komendy mutujące wymagają `context.approved: true`.
- `dry_run: true` nigdy nie wysyła komend ruchu do silnika.
- `steps` są traktowane jako mikro-kroki Tic, bo Tic operuje na pozycjach w mikro-krokach.
- Host USB używa `exec.Command` z listą argumentów, bez shella.
- Nie ustawiaj prądu większego niż pozwala silnik i chłodzenie.
