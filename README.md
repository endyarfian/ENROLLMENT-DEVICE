# Enrolment Device 1.0

Firmware for the USB-connected fingerprint enrollment terminal used by Fleet Device 2.0.

## Hardware baseline

- ESP32-C3 SuperMini, 16-pin variant
- 0.96-inch 128x64 I2C OLED (SSD1306 assumed; verify controller/address)
- Standard 3.3 V GROW R503 fingerprint sensor
- USB-C native USB CDC serial
- PlatformIO with Arduino framework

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

Verify the exact sensor model, connector pin numbering, board silkscreen and OLED controller before wiring. This baseline is for standard 3.3 V R503, not R503-5V. Never identify connector pins by wire color. GPIO18/19 are reserved for native USB; avoid boot-strapping pins. Confirm the 3.3 V regulator capacity and add local sensor decoupling.

## Firmware stages

- P0: OLED, R503 UART detection, WAKEUP touch, display sleep/wake.
- P1: read-only image capture and feature conversion into temporary buffer 1.
- Later: dashboard-controlled enrollment and ENROLL/1 protocol.

## Build

Open this repository in VS Code with PlatformIO. Build and upload the enrolment_device environment, then open the serial monitor at 115200 baud.

The esp32-c3-devkitm-1 target and USB CDC flags are initial settings for this board baseline, not yet validated against every SuperMini clone. This project has not yet been locally compiled or hardware-tested by the assistant.

## P1 test

Serial commands: HELP, INFO, COUNT, CAPTURE. Place the same finger and run CAPTURE three times, lifting the finger between attempts. A successful run prints IMAGE_CAPTURE: OK, FEATURE_CONVERSION: OK and P1_RESULT: PASS.

P1 does not create, store, search, delete or clear templates. COUNT only reads the existing count. Feature conversion uses temporary sensor buffer 1.
