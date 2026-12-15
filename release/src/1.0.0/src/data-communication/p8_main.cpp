// A.T.O.M. Enrollment Protocol - P8 data communication firmware entry point.
// P6 protocol modules are coordinated here with P7 stabilization changes.
// This file is isolated from P7 so template export can be developed without changing the stabilization baseline.

#include <Arduino.h>
#include <HWCDC.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Fingerprint.h>
#include <cstring>
#include "pin_config.h"
#include "protocol_handler.h"
#include "template_export_service.h"
#include "../firmware-stabilization/P6.1-A-json-lines/json_line_transport.h"
#include "../firmware-stabilization/P6.1-B-handshake-status/session_manager.h"
#include "../firmware-stabilization/P6.1-C-events/device_event_manager.h"
#include "../firmware-stabilization/P6.2-A-template-count/template_count_service.h"
#include "../firmware-stabilization/P6.2-B-template-slot/template_slot_service.h"
#include "../firmware-stabilization/P6.2-C-slot-allocation/slot_allocation_service.h"
#include "../firmware-stabilization/P6.3-A-enrollment-preparation/enrollment_preparation_service.h"
#include "../firmware-stabilization/P6.3-B-fingerprint-capture/fingerprint_capture_service.h"
#include "../firmware-stabilization/P6.3-C-template-enrollment/template_enrollment_service.h"
#include "../firmware-stabilization/P6.4-B-r503-led-feedback/r503_led_feedback_service.h"

namespace {
HardwareSerial FingerSerial(1);
Adafruit_Fingerprint finger(&FingerSerial);
Adafruit_SSD1306 oled(HardwareConfig::OLED_WIDTH, HardwareConfig::OLED_HEIGHT, &Wire, -1);
AtomicProtocol::JsonLineTransport transport(Serial);
AtomicProtocol::SessionManager session;
AtomicProtocol::DeviceEventManager events;

uint32_t lastFingerPollAt = 0;
constexpr uint32_t FINGER_POLL_INTERVAL_MS = 150;
uint32_t lastR503RecoveryAt = 0;
constexpr uint32_t R503_RECOVERY_INTERVAL_MS = 5000;
constexpr uint8_t R503_FAILURES_BEFORE_RECOVERY = 3;
uint8_t consecutiveR503Failures = 0;


AtomicProtocol::DeviceStatus deviceStatus = {
    false, false, false, false, false, false, false, 0,
    false, 0, false, false, 0
};

void emitError(const char *code, const String &requestLine = String()) {
  JsonDocument request;
  JsonDocument response;
  response["type"] = "response";
  response["protocol"] = AtomicProtocol::PROTOCOL_VERSION;

  if (deserializeJson(request, requestLine) == DeserializationError::Ok &&
      request["id"].is<const char *>()) {
    const char *id = request["id"].as<const char *>();
    if (id != nullptr && strlen(id) > 0 &&
        strlen(id) <= AtomicProtocol::MAX_COMMAND_ID_LENGTH) {
      response["id"] = id;
    } else {
      response["id"] = nullptr;
    }
  } else {
    response["id"] = nullptr;
  }

  response["status"] = "error";
  response["data"]["code"] = code;
  String line;
  serializeJson(response, line);
  Serial.println(line);
}

bool requestCommandIs(const String &line, const char *expected) {
  JsonDocument request;
  if (deserializeJson(request, line) != DeserializationError::Ok) return false;
  return request["type"] == "command" && request["command"] == expected;
}

bool responseIsSuccessful(const String &line) {
  JsonDocument response;
  if (deserializeJson(response, line) != DeserializationError::Ok) return false;
  return response["type"] == "response" && response["status"] == "ok";
}

void processReceivedLine(const String &line) {
  if (line.length() == 0) return;
  deviceStatus.wakeupPinLow = (digitalRead(Pins::R503_WAKEUP) == LOW);

  // A USB connection alone is not an authorized protocol session. Before
  // activation, only HELLO may reach the protocol handler. In particular,
  // no template refresh or enrollment service may access the R503.
  if (!session.isActive()) {
    if (!requestCommandIs(line, "HELLO")) {
      emitError("SESSION_REQUIRED", line);
      return;
    }

    String helloResponse;
    helloResponse.reserve(512);
    AtomicProtocol::handleLine(line, helloResponse, deviceStatus);
    if (helloResponse.length() > 0) Serial.println(helloResponse);

    if (session.activateAfterSuccessfulHello(line, helloResponse)) {
      AtomicProtocol::resetEnrollmentPreparation();
      AtomicProtocol::resetFingerprintCapture();
      events.resetSessionEvents();
      events.serviceHandshakeEvents(deviceStatus);
    }
    return;
  }

  AtomicProtocol::refreshTemplateCountForRequest(line, finger, deviceStatus);
  AtomicProtocol::refreshTemplateSlotForRequest(line, finger, deviceStatus);
  AtomicProtocol::refreshNextAvailableSlotForRequest(line, finger, deviceStatus);

  String response;
  response.reserve(512);
  const bool enrollmentCommand =
      AtomicProtocol::handleEnrollmentPreparation(
          line, response, finger, deviceStatus, session.isActive());

  const bool captureCommand =
      AtomicProtocol::handleFingerprintCapture(
          line, response, finger, deviceStatus, session.isActive());

  const bool templateEnrollmentCommand =
      AtomicProtocol::handleTemplateEnrollment(
          line, response, finger, deviceStatus, session.isActive());

  const bool temporaryTemplateDeletionCommand =
      AtomicProtocol::handleTemporaryTemplateDeletion(
          line, response, finger, deviceStatus, session.isActive());

  const bool templateExportCommand =
      AtomicProtocol::handleTemplateExport(
          line, response, finger, FingerSerial, deviceStatus, session.isActive());

  if (!enrollmentCommand && !captureCommand && !templateEnrollmentCommand &&
      !temporaryTemplateDeletionCommand && !templateExportCommand) {
    AtomicProtocol::handleLine(line, response, deviceStatus);
  }

  if (requestCommandIs(line, "ENROLL_COMMIT") && responseIsSuccessful(response)) {
    // Keep the prepared slot reservation alive until the database confirms
    // persistence and ENROLL_DELETE_TEMPORARY verifies sensor-side cleanup.
    AtomicProtocol::resetFingerprintCapture();
  }
  if (requestCommandIs(line, "ENROLL_DELETE_TEMPORARY") && responseIsSuccessful(response)) {
    AtomicProtocol::resetFingerprintCapture();
  }

  if ((requestCommandIs(line, "ENROLL_CANCEL") ||
       requestCommandIs(line, "ENROLL_PREPARE")) &&
      responseIsSuccessful(response)) {
    AtomicProtocol::resetFingerprintCapture();
  }

  const bool ledFeedbackCommand =
      requestCommandIs(line, "ENROLL_PREPARE") ||
      requestCommandIs(line, "ENROLL_CANCEL") ||
      requestCommandIs(line, "ENROLL_CAPTURE_FIRST") ||
      requestCommandIs(line, "ENROLL_CAPTURE_SECOND") ||
      requestCommandIs(line, "ENROLL_COMMIT");
  if (ledFeedbackCommand) {
    AtomicProtocol::showR503LedResult(
        finger, responseIsSuccessful(response),
        requestCommandIs(line, "ENROLL_CANCEL"), millis());
  }

  if (response.length() > 0) Serial.println(response);

  if (session.activateAfterSuccessfulHello(line, response)) {
    AtomicProtocol::resetEnrollmentPreparation();
    AtomicProtocol::resetFingerprintCapture();
    events.resetSessionEvents();
    events.serviceHandshakeEvents(deviceStatus);
  }
}

void pollUsbSerial() {
  String line;
  bool overlongLine = false;
  if (!transport.poll(line, overlongLine)) return;
  if (overlongLine) {
    emitError("INVALID_MESSAGE");
    return;
  }
  processReceivedLine(line);
}

// HWCDC::isPlugged() uses the USB Serial/JTAG SOF-based host-presence check.
// Its result can briefly flap on an otherwise active connection. Require a
// continuous absence interval before ending the authorized session; a single
// transient false sample must not invalidate a working Web Serial session.
// This detects physical host/bus absence, not necessarily a browser port close
// while the USB host remains attached.
constexpr uint32_t USB_DETACH_DEBOUNCE_MS = 1000;
uint32_t usbAbsentSince = 0;
bool usbAbsenceTiming = false;

void handleUsbConnectionState() {
  if (!session.isActive()) {
    usbAbsenceTiming = false;
    return;
  }

  if (HWCDC::isPlugged()) {
    usbAbsenceTiming = false;
    return;
  }

  const uint32_t now = millis();
  if (!usbAbsenceTiming) {
    usbAbsentSince = now;
    usbAbsenceTiming = true;
    return;
  }

  if (now - usbAbsentSince < USB_DETACH_DEBOUNCE_MS) return;

  session.deactivate();
  AtomicProtocol::resetTemplateExportCache();
  usbAbsenceTiming = false;
  AtomicProtocol::resetEnrollmentPreparation();
  AtomicProtocol::resetFingerprintCapture();
  events.resetSessionEvents();
}

// Reconnect/re-verify is rate-limited. verifyPassword() and getParameters()
// are read-only sensor commands; no template index or template data is changed.
void attemptR503Recovery(uint32_t now) {
  if (now - lastR503RecoveryAt < R503_RECOVERY_INTERVAL_MS) return;
  lastR503RecoveryAt = now;

  FingerSerial.end();
  FingerSerial.begin(HardwareConfig::R503_BAUD, SERIAL_8N1,
                     Pins::R503_RX, Pins::R503_TX);
  finger.begin(HardwareConfig::R503_BAUD);

  const bool verified = finger.verifyPassword();
  const bool parametersReady =
      verified && finger.getParameters() == FINGERPRINT_OK;

  deviceStatus.sensorReady = parametersReady;
  deviceStatus.fingerStateKnown = false;
  deviceStatus.templateCountKnown = false;
  deviceStatus.templateSlotKnown = false;
  deviceStatus.nextAvailableSlotKnown = false;
  consecutiveR503Failures = 0;

  AtomicProtocol::beginR503LedFeedback(finger, parametersReady);
}

void initializeHardware() {
  Wire.begin(Pins::OLED_SDA, Pins::OLED_SCL);
  deviceStatus.oledReady = oled.begin(SSD1306_SWITCHCAPVCC, HardwareConfig::OLED_I2C_ADDRESS);
  deviceStatus.displayAwake = deviceStatus.oledReady;

  FingerSerial.begin(HardwareConfig::R503_BAUD, SERIAL_8N1, Pins::R503_RX, Pins::R503_TX);
  finger.begin(HardwareConfig::R503_BAUD);
  deviceStatus.sensorReady =
      finger.verifyPassword() && finger.getParameters() == FINGERPRINT_OK;

  pinMode(Pins::R503_WAKEUP, INPUT_PULLUP);
  deviceStatus.wakeupPinLow = (digitalRead(Pins::R503_WAKEUP) == LOW);
  AtomicProtocol::beginR503LedFeedback(finger, deviceStatus.sensorReady);

  if (deviceStatus.oledReady) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.println("A.T.O.M. Enrollment");
    oled.println("Protocol P8");
    oled.println(deviceStatus.sensorReady ? "R503: READY" : "R503: ERROR");
    oled.display();
  }
}

// getImage() only checks the temporary image buffer. It does not access stored
// templates and does not create, search, load, store, or delete them.
void pollFingerPresence() {
  const uint32_t now = millis();
  if (!deviceStatus.sensorReady) {
    deviceStatus.fingerStateKnown = false;
    AtomicProtocol::observeFingerprintPresence(false, false);
    events.updateFingerPresence(false, false, session.isActive());
    attemptR503Recovery(now);
    return;
  }
  if (now - lastFingerPollAt < FINGER_POLL_INTERVAL_MS) return;
  lastFingerPollAt = now;

  const uint8_t result = finger.getImage();
  if (result != FINGERPRINT_OK && result != FINGERPRINT_NOFINGER) {
    deviceStatus.fingerStateKnown = false;
    AtomicProtocol::observeFingerprintPresence(false, false);
    events.updateFingerPresence(false, false, session.isActive());
    if (consecutiveR503Failures < R503_FAILURES_BEFORE_RECOVERY) {
      ++consecutiveR503Failures;
    }
    if (consecutiveR503Failures >= R503_FAILURES_BEFORE_RECOVERY) {
      deviceStatus.sensorReady = false;
      deviceStatus.templateCountKnown = false;
      deviceStatus.templateSlotKnown = false;
      deviceStatus.nextAvailableSlotKnown = false;
      AtomicProtocol::beginR503LedFeedback(finger, false);
      attemptR503Recovery(now);
    }
    return;
  }

  consecutiveR503Failures = 0;
  const bool currentPresent = (result == FINGERPRINT_OK);
  deviceStatus.fingerStateKnown = true;
  deviceStatus.fingerPresent = currentPresent;
  AtomicProtocol::updateR503LedFeedback(finger, currentPresent, now);
  AtomicProtocol::observeFingerprintPresence(true, currentPresent);
  const bool fingerprintEventsEnabled =
      !AtomicProtocol::isR503LedFeedbackActive(now);
  events.updateFingerPresence(currentPresent, true, session.isActive(),
                              fingerprintEventsEnabled);
}
} // namespace

void setup() {
  Serial.begin(HardwareConfig::USB_BAUD);
  const uint32_t startedAt = millis();
  while (!Serial && (millis() - startedAt) < 8000UL) delay(10);
  initializeHardware();
}

void loop() {
  handleUsbConnectionState();
  pollUsbSerial();
  pollFingerPresence();
  events.serviceFingerEvents(session.isActive());
  delay(2);
}
