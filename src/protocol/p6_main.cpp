// P6.1-B - A.T.O.M. Enrollment Protocol handshake and device status
// Transport: USB CDC, UTF-8 JSON Lines, LF delimiter.
// This stage does not enroll, search, read, write, or delete fingerprint templates.

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Fingerprint.h>
#include "pin_config.h"
#include "protocol_handler.h"

namespace {

HardwareSerial FingerSerial(1);
Adafruit_Fingerprint finger(&FingerSerial);
Adafruit_SSD1306 oled(HardwareConfig::OLED_WIDTH, HardwareConfig::OLED_HEIGHT,
                      &Wire, -1);

String rxLine;
bool discardingOverlongLine = false;
uint32_t lastFingerPollAt = 0;
constexpr uint32_t FINGER_POLL_INTERVAL_MS = 150;

AtomicProtocol::DeviceStatus deviceStatus = {
    false, false, false, false, false, false
};

void emitError(const char *code) {
  String line;
  line.reserve(160);
  line = "{\"type\":\"response\",\"protocol\":\"1.0\",\"id\":null,"
         "\"status\":\"error\",\"data\":{\"code\":\"";
  line += code;
  line += "\"}}";
  Serial.println(line);
}

void processReceivedLine() {
  if (rxLine.length() == 0) return;

  deviceStatus.wakeupPinLow = (digitalRead(Pins::R503_WAKEUP) == LOW);

  String response;
  response.reserve(512);
  AtomicProtocol::handleLine(rxLine, response, deviceStatus);
  if (response.length() > 0) {
    Serial.println(response);
  }
  rxLine = "";
}

void pollUsbSerial() {
  while (Serial.available() > 0) {
    const char c = static_cast<char>(Serial.read());

    if (c == '\n') {
      if (discardingOverlongLine) {
        emitError("INVALID_MESSAGE");
        discardingOverlongLine = false;
        rxLine = "";
      } else {
        if (rxLine.endsWith("\r")) rxLine.remove(rxLine.length() - 1);
        processReceivedLine();
      }
      continue;
    }

    if (discardingOverlongLine) continue;

    if (rxLine.length() >= AtomicProtocol::MAX_LINE_LENGTH) {
      rxLine = "";
      discardingOverlongLine = true;
      continue;
    }

    rxLine += c;
  }
}

void initializeHardware() {
  Wire.begin(Pins::OLED_SDA, Pins::OLED_SCL);
  deviceStatus.oledReady =
      oled.begin(SSD1306_SWITCHCAPVCC, HardwareConfig::OLED_I2C_ADDRESS);
  deviceStatus.displayAwake = deviceStatus.oledReady;

  FingerSerial.begin(HardwareConfig::R503_BAUD, SERIAL_8N1,
                     Pins::R503_RX, Pins::R503_TX);
  finger.begin(HardwareConfig::R503_BAUD);
  deviceStatus.sensorReady = finger.verifyPassword();

  pinMode(Pins::R503_WAKEUP, INPUT_PULLUP);
  deviceStatus.wakeupPinLow = (digitalRead(Pins::R503_WAKEUP) == LOW);

  if (deviceStatus.oledReady) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.println("A.T.O.M. Enrollment");
    oled.println("Protocol P6.1-B");
    oled.println(deviceStatus.sensorReady ? "R503: READY" : "R503: ERROR");
    oled.display();
  }
}

// Read only the live image buffer to determine finger presence.
// This does not create, search, load, store, or delete fingerprint templates.
void pollFingerPresence() {
  if (!deviceStatus.sensorReady) {
    deviceStatus.fingerStateKnown = false;
    return;
  }

  const uint32_t now = millis();
  if (now - lastFingerPollAt < FINGER_POLL_INTERVAL_MS) return;
  lastFingerPollAt = now;

  const uint8_t result = finger.getImage();
  if (result == FINGERPRINT_OK || result == FINGERPRINT_NOFINGER) {
    deviceStatus.fingerStateKnown = true;
    deviceStatus.fingerPresent = (result == FINGERPRINT_OK);
  } else {
    deviceStatus.fingerStateKnown = false;
  }
}

} // namespace

void setup() {
  Serial.begin(HardwareConfig::USB_BAUD);

  const uint32_t startedAt = millis();
  while (!Serial && (millis() - startedAt) < 8000UL) {
    delay(10);
  }

  initializeHardware();
}

void loop() {
  pollUsbSerial();
  pollFingerPresence();
  delay(2);
}
