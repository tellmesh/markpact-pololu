# Wiring and safety notes

## PC/RPi USB mode

1. Configure the Tic T249 using Pololu Tic Control Center.
2. Set control mode to `Serial / I²C / USB`.
3. Connect the Tic to PC/RPi using USB Micro-B.
4. Install Pololu Tic software so `ticcmd` is available.
5. If multiple Tic devices are connected, set `TIC_SERIAL`.

## ESP32 I²C mode

Minimal wiring:

```text
ESP32 GND  -> Tic GND
ESP32 SDA  -> Tic SDA/AN
ESP32 SCL  -> Tic SCL
```

Defaults in `esp32/platformio.ini`:

```text
SDA = GPIO 21
SCL = GPIO 22
I2C address = 14
```

Tic configuration:

```text
Control mode: Serial / I²C / USB
Device number: 14
```

## Motor power

Tic T249 motor VIN is not supplied from ESP32 or USB. Use a separate motor supply within Tic T249 limits and set current limit to your motor.

## Motion safety

- Test all movement with `dry_run: true` first.
- Keep the motor uncoupled from dangerous mechanics during first test.
- Add hardware E-stop for real machines.
- Do not rely only on software approval for physical safety.
- Set conservative current, speed and acceleration limits.
