# Enrolment Device 1.0

USB-connected fingerprint enrollment terminal for Fleet Device 2.0.

## Hardware baseline

- ESP32-C3 SuperMini, 16-pin variant
- 0.96-inch 128x64 I2C OLED (SSD1306 assumed; verify controller/address)
- Standard 3.3 V GROW R503 fingerprint sensor
- USB-C native USB CDC serial
- PlatformIO + Arduino framework

## Baseline pinout

| ESP32-C3 GPIO | Connection | Purpose |
|---|---|---|
| GPIO0 | OLED SDA | I2C data |
| GPIO1 | OLED SCL | I2C clock |
| GPIO4 | R503 TXD | MCU UART RX |
| GPIO5 | R503 RXD | MCU UART TX |
| GPIO6 | R503 WAKEUP | Active-low touch input |
| 3V3 | OLED VCC, R503 pin 1 and pin 6 | Supply |
| GND | All grounds | Common ground |
| USB-C | Computer | USB CDC |

Verify exact sensor model, connector pin numbering, board silkscreen and OLED controller before wiring. This baseline is for standard 3.3 V R503, not R503-5V. Never identify connector pins by wire color. Confirm regulator capacity and local sensor decoupling.

## P0–P5 test firmware

Each stage has its own source folder under `src/tests/` and a test checklist under `tests/`. Select one environment at a time in PlatformIO.

| Stage | Purpose | Build environment | Persistent template writes |
|---|---|---|---|
| P0 | OLED, R503 handshake, WAKEUP, sleep/wake | `p0` | No |
| P1 | Read-only image capture + temporary feature conversion | `p1` | No |
| P2 | Enroll one test finger into a confirmed empty slot | `p2` | Yes, one slot |
| P3 | Search/verify enrolled finger | `p3` | No |
| P4 | USB serial `ENROLL/1` protocol smoke test | `p4` | No |
| P5 | Host-command/display workflow smoke test | `p5` | No |

### Build and upload

In VS Code PlatformIO, select the matching environment (e.g. `p0`) and run Build, then Upload. Or use the PlatformIO CLI:

```bash
pio run -e p0
pio run -e p1
pio run -e p2
pio run -e p3
pio run -e p4
pio run -e p5
pio run -e p0 -t upload
```

Open Serial Monitor at 115200 baud. Use the matching checklist in `tests/Px/TEST_PLAN.md`.

**Important:** P2 writes a template to the selected slot. Use a dedicated test sensor or a slot confirmed empty; never use an operator's slot. The P2 firmware checks the slot before writing and aborts if it reports occupied or cannot be checked safely. Do not erase templates as part of routine testing.

The ESP32-C3 target and USB CDC flags are initial settings for this SuperMini baseline. Build and hardware compatibility still need to be confirmed on the user's exact board and sensor. The code has not been locally compiled or independently hardware-tested by the assistant.

## Not included yet

P5 is a device-side serial/display smoke test, not production dashboard integration. Random idle character animation, love/angry animation assets, real browser Web Serial integration, authenticated server transfer, encrypted template packages, and production enrollment workflow remain future implementation stages.