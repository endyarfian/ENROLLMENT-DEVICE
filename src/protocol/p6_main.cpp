// P6.2-A - Read-only fingerprint template inventory command.
// Transport: USB CDC, UTF-8 JSON Lines, LF delimiter.
// P6.1 event behavior is retained. Only the template count is queried;
// no template content is read, written, loaded, searched, or deleted.

#include <Arduino.h>
#include <ArduinoJson.h>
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
bool handshakeComplete = false;
bool deviceReadyEventSent = false;
bool deviceWarningEventSent = false;
bool previousFingerStateKnown = false;
bool previousFingerPresent = false;
bool fingerEventPending = false;
bool pendingFingerPresent = false;

uint32_t lastFingerPollAt = 0;
constexpr uint32_t FINGER_POLL_INTERVAL_MS = 150;

AtomicProtocol::DeviceStatus deviceStatus = {
    false, false, false, false, false, false, false, 0
};

void emitEvent(const char *eventName, bool includeFingerState = false,
               bool fingerPresent = false) {
  JsonDocument event;
  event["type"] = "event";
  event["protocol"] = AtomicProtocol::PROTOCOL_VERSION;
  event["event"] = eventName;

  if (includeFingerState) {
    event["data"]["finger_present"] = fingerPresent;
  } else {
    event["data"].to<JsonObject>();
  }

  String line;
  line.reserve(192);
  serializeJson(event, line);
  Serial.println(line);
}

void serviceHandshakeEvents() {
  if (!handshakeComplete) return;

  if (!deviceReadyEventSent) {
    emitEvent("DEVICE_READY");
    deviceReadyEventSent = true;
  }

  if (!deviceStatus.oledReady || !deviceStatus.sensorReady) {
    if (!deviceWarningEventSent) {
      emitEvent("DEVICE_WARNING");
      deviceWarningEventSent = true;
    }
  }
}

void serviceFingerEvents() {
  if (!handshakeComplete || !fingerEventPending) return;

  emitEvent(pendingFingerPresent ? "FINGER_DETECTED" : "FINGER_REMOVED",
            true, pendingFingerPresent);
  fingerEventPending = false;
}

void emitError(const char *code) {
  JsonDocument response;
  response["type"] = "response";
  response["protocol"] = AtomicProtocol::PROTOCOL_VERSION;
  response["id"] = nullptr;
  response["status"] = "error";
  response["data"]["code"] = code;

  String line;
  serializeJson(response, line);
  Serial.println(line);
}

void refreshTemplateCountForRequest(const String &line) {
  JsonDocument request;
  if (deserializeJson(request, line) != DeserializationError::Ok) return;
  if (request["type"] != "command" ||
      request["command"] != "GET_TEMPLATE_COUNT") {
    return;
  }

  if (!deviceStatus.sensorReady) {
    deviceStatus.templateCountKnown = false;
    return;
  }

  const uint8_t result = finger.getTemplateCount();
  deviceStatus.templateCountKnown = (result == FINGERPRINT_OK);
  if (deviceStatus.templateCountKnown) {
    deviceStatus.templateCount = finger.templateCount;
  }
}

void processReceivedLine() {
  if (rxLine.length() == 0) return;

  deviceStatus.wakeupPinLow = (digitalRead(Pins::R503_WAKEUP) == LOW);

  // Detect HELLO so event transmission can be enabled only after its response.
  JsonDocument request;
  bool isHello = false;
  if (deserializeJson(request, rxLine) == DeserializationError::Ok &&
      request["type"] == "command" &&
      request["command"] == "HELLO" &&
      request["protocol"] == AtomicProtocol::PROTOCOL_VERSION) {
    isHello = true;
  }

  refreshTemplateCountForRequest(rxLine);

  String response;
  response.reserve(512);
  AtomicProtocol::handleLine(rxLine, response, deviceStatus);
  if (response.length() > 0) {
    Serial.println(response);
  }

  if (isHello) {
    handshakeComplete = true;
    serviceHandshakeEvents();
    serviceFingerEvents();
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
    oled.println("Protocol P6.2-A");
    oled.println(deviceStatus.sensorReady ? "R503: READY" : "R503: ERROR");
    oled.display();
  }
}

// Read only the live image buffer. No template create/search/load/store/delete.
void pollFingerPresence() {
  if (!deviceStatus.sensorReady) {
    deviceStatus.fingerStateKnown = false;
    return;
  }

  const uint32_t now = millis();
  if (now - lastFingerPollAt < FINGER_POLL_INTERVAL_MS) return;
  lastFingerPollAt = now;

  const uint8_t result = finger.getImage();
  if (result != FINGERPRINT_OK && result != FINGERPRINT_NOFINGER) {
    deviceStatus.fingerStateKnown = false;
    return;
  }

  const bool currentPresent = (result == FINGERPRINT_OK);
  deviceStatus.fingerStateKnown = true;
  deviceStatus.fingerPresent = currentPresent;

  if (!previousFingerStateKnown) {
    previousFingerPresent = currentPresent;
    previousFingerStateKnown = true;
    return;
  }

  if (currentPresent != previousFingerPresent) {
    previousFingerPresent = currentPresent;
    if (handshakeComplete) {
      pendingFingerPresent = currentPresent;
      fingerEventPending = true;
    }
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
  serviceFingerEvents();
  delay(2);
}
