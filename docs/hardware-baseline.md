# Hardware Baseline — Enrolment Device 1.0

## Board and peripherals

| Item | Baseline | Notes |
|---|---|---|
| MCU | ESP32-C3 SuperMini, 16-pin | PlatformIO target is `esp32-c3-devkitm-1`; exact clone/revision should be verified |
| Display | 0.96-inch, 128×64 I²C OLED | SSD1306 assumed; configured address `0x3C` |
| Fingerprint | GROW R503 | Standard 3.3 V variant baseline; WAKEUP enabled |
| Host connection | USB-C, native USB CDC | Web Serial / JSON Lines |
| Framework | Arduino via PlatformIO | ESP32 platform in `platformio.ini` |

## Pin mapping

| ESP32-C3 | Peripheral connection | Function |
|---|---|---|
| GPIO0 | OLED SDA | I²C data |
| GPIO1 | OLED SCL | I²C clock |
| GPIO4 | R503 TXD | UART RX into MCU |
| GPIO5 | R503 RXD | UART TX from MCU |
| GPIO6 | R503 WAKEUP | Active-low wake/touch input |
| 3V3 | OLED VCC and R503 supply pins per verified sensor pinout | Supply |
| GND | OLED/R503 ground | Common ground |
| USB-C | Computer | Native USB CDC |

## Communication settings

- OLED I²C address: `0x3C` (verify the actual module).
- R503 UART: 57600 baud.
- USB CDC serial: 115200 baud.
- PlatformIO upload speed: 460800 baud.

## Electrical and handling cautions

1. Confirm the exact R503 variant and connector pin numbering against its label/datasheet. Do not identify pins from wire color.
2. Do not assume an R503-5V module; this project baseline is the standard 3.3 V variant.
3. Confirm the ESP32-C3 board revision and its 3.3 V regulator capacity for the OLED and sensor.
4. Use a common ground and suitable local decoupling near the sensor.
5. Avoid repurposing native USB-related pins GPIO18/GPIO19. Treat strapping/onboard LED pins as board-specific until verified.
6. Keep Fleet Device ESP32-S3 wiring separate. The Fleet Device schematic's R503 pin mapping is not this ESP32-C3 mapping.

## Firmware behavior baseline

- Production OLED inactivity timeout target: 10 minutes.
- P0/P5 test firmware has used shorter test-only timeouts; do not confuse those with the production target.
- OLED sleep must not stop MCU execution, R503 monitoring, or USB serial communication.
- Interrupt handlers should remain minimal; perform sensor, serial, and display work in the main loop.

See `include/pin_config.h` for the compile-time pin definitions.
