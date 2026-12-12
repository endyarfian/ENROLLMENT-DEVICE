#pragma once
#include <Arduino.h>

namespace Pins {
constexpr uint8_t OLED_SDA = 0;
constexpr uint8_t OLED_SCL = 1;
constexpr int R503_RX = 4;          // MCU RX <- sensor TXD
constexpr int R503_TX = 5;          // MCU TX -> sensor RXD
constexpr uint8_t R503_WAKEUP = 6;  // Active LOW
}

namespace HardwareConfig {
constexpr uint8_t OLED_I2C_ADDRESS = 0x3C; // Verify actual module
constexpr uint32_t R503_BAUD = 57600;      // Verify sensor setting
constexpr uint32_t USB_BAUD = 115200;
constexpr uint32_t DISPLAY_SLEEP_MS = 10UL * 60UL * 1000UL;
constexpr uint8_t OLED_WIDTH = 128;
constexpr uint8_t OLED_HEIGHT = 64;
}
