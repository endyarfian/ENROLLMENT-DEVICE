# Hardware Baseline — A.T.O.M. Enrollment Device 1.0.0

## Board and peripherals

| Item | Current baseline | Notes |
|---|---|---|
| MCU | ESP32-C3 SuperMini, 16-pin | PlatformIO target `esp32-c3-devkitm-1`; clones may differ |
| Display | 128×64 I²C OLED | SSD1306, address 0x3C |
| Fingerprint | GROW R503 | WAKEUP enabled; verify exact sensor variant and pinout |
| Host connection | USB-C native USB CDC | Web Serial / JSON Lines |
| Framework | Arduino via PlatformIO | `espressif32@9.0.0` |

## Pin mapping

| ESP32-C3 | Peripheral | Function |
|---|---|---|
| GPIO0 | OLED SDA | I²C data |
| GPIO1 | OLED SCL | I²C clock |
| GPIO4 | R503 TXD | UART RX into MCU |
| GPIO5 | R503 RXD | UART TX from MCU |
| GPIO6 | R503 WAKEUP | Active-low touch/wake input |
| 3V3 | OLED and R503 supply pins, per exact module pinout | Supply |
| GND | OLED and R503 | Common ground |
| USB-C | Computer | Native USB CDC |

## Communication and build settings

- OLED I²C address: `0x3C`.
- R503 UART: 57600 baud.
- USB CDC: 115200 baud.
- PlatformIO upload speed: 460800 baud.
- Board target: `esp32-c3-devkitm-1`.
- USB CDC build flags are required by the current PlatformIO configurations:
  `ARDUINO_USB_MODE=1` and `ARDUINO_USB_CDC_ON_BOOT=1`.

See `include/pin_config.h` and `release/src/1.0.0/platformio.ini` for source-of-truth configuration.

## Current 1.0.0 display and idle behavior

- Idle OLED status identifies A.T.O.M. Enrollment Device and shows USB session state plus sensor ready/error.
- After 30 seconds without dashboard commands or touch, an idle animation begins. The happy animation is shown first; subsequent animations are selected randomly from the 16 retained runtime bitmap assets.
- A touch during an idle animation returns the display to the idle status.
- After 2 minutes without dashboard commands or touches, provided no finger is held on the sensor, the OLED and R503 aura LED turn off.
- A dashboard command or active-low R503 WAKEUP touch wakes the display. Touch wake is suppressed until the finger is released.
- After a successful enrollment, the success indication is held for 5 seconds, then returns to idle. Success must only be shown after database persistence and confirmed cleanup of the corresponding temporary sensor template(s).

These are firmware behavior targets/source facts; physical timing and visual behavior must be judged from the user's hardware test, not inferred from a build result.

## Electrical and handling cautions

1. Confirm exact R503 variant and connector pin numbering from its label/datasheet. Never identify sensor pins by wire color alone.
2. Do not assume a 5 V R503 module; verify the specific module's supply requirements.
3. Confirm the ESP32-C3 board revision and 3.3 V regulator capacity for the OLED and sensor.
4. Use a common ground and suitable local decoupling near the sensor.
5. Avoid repurposing native USB pins GPIO18/GPIO19.
6. Keep Fleet Device ESP32-S3 wiring separate; its pin mapping is not this ESP32-C3 mapping.

## Sensor diagnosis note — Sensor #1

Two R503 sensors have been tested on the same ESP32-C3/circuit. Sensor #2 has worked through the normal P8.8 integration. Sensor #1's database was explicitly cleared and its count verified as zero. Later raw-protocol diagnostics repeatedly received valid confirmation responses for GET_PARAMETERS, GET_TEMPLATE_COUNT (count zero) and VERIFY_PASSWORD with the default password. However, the normal P8.8 firmware integration has still reported `SENSOR_UNAVAILABLE` after USB handshake. This is an unresolved Sensor #1 integration/initialization issue; raw protocol ACKs alone do not prove end-to-end enrollment operation.

Do not run erase again. Do not run recovery firmware. No further destructive sensor operation is authorized by this documentation.

