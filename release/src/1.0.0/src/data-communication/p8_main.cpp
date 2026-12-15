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
#include <esp_system.h>
#include "../emoji/runtime_happy.h"
#include "../emoji/runtime_smile.h"
#include "../emoji/runtime_giggle.h"
#include "../emoji/runtime_love.h"
#include "../emoji/runtime_adore.h"
#include "../emoji/runtime_angry.h"
#include "../emoji/runtime_furious.h"
#include "../emoji/runtime_irritated.h"
#include "../emoji/runtime_evil.h"
#include "../emoji/runtime_laughing.h"
#include "../emoji/runtime_scared.h"
#include "../emoji/runtime_sick.h"
#include "../emoji/runtime_sleepy.h"
#include "../emoji/runtime_sneeze.h"
#include "../emoji/runtime_squint.h"
#include "../emoji/runtime_weeping.h"
#include "../assets/oled/p8_oled_assets.h"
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

enum class DisplayScene : uint8_t { IDLE_STATUS, IDLE_ANIMATION, ENROLLMENT };
struct EmojiAnimation { const uint8_t *const *frames; uint8_t frameCount; };

DisplayScene displayScene = DisplayScene::IDLE_STATUS;
EmojiAnimation activeAnimation = {nullptr, 0};
uint8_t animationFrameIndex = 0;
uint32_t lastAnimationFrameAt = 0;
uint32_t lastActivityAt = 0;
bool enrollmentUiActive = false;
bool successScreenActive = false;
uint32_t successScreenStartedAt = 0;
bool displaySleeping = false;
bool lastUsbConnected = false;
bool suppressTouchReactionUntilLift = false;
bool fingerprintMismatchSequenceActive = false;
bool fingerprintMismatchFailedScreenShown = false;
uint32_t fingerprintMismatchStartedAt = 0;

const EmojiAnimation IDLE_EMOJIS[] = {
  {emojiHappyFrames, emojiHappyFrameCount}, {emojiSmileFrames, emojiSmileFrameCount},
  {emojiGiggleFrames, emojiGiggleFrameCount}, {emojiLoveFrames, emojiLoveFrameCount},
  {emojiAdoreFrames, emojiAdoreFrameCount}, {emojiAngryFrames, emojiAngryFrameCount},
  {emojiFuriousFrames, emojiFuriousFrameCount}, {emojiIrritatedFrames, emojiIrritatedFrameCount},
  {emojiEvilFrames, emojiEvilFrameCount}, {emojiLaughingFrames, emojiLaughingFrameCount},
  {emojiScaredFrames, emojiScaredFrameCount}, {emojiSickFrames, emojiSickFrameCount},
  {emojiSleepyFrames, emojiSleepyFrameCount}, {emojiSneezeFrames, emojiSneezeFrameCount},
  {emojiSquintFrames, emojiSquintFrameCount}, {emojiWeepingFrames, emojiWeepingFrameCount}
};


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



void drawCenteredText(const char *text, int16_t y) {
  int16_t x = 0, boundsY = 0;
  uint16_t width = 0, height = 0;
  oled.getTextBounds(text, 0, y, &x, &boundsY, &width, &height);
  oled.setCursor((128 - static_cast<int16_t>(width)) / 2, y);
  oled.print(text);
}

void drawIdleStatus() {
  if (!deviceStatus.oledReady || displaySleeping) return;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  drawCenteredText("A.T.O.M", 1);
  drawCenteredText("ENROLLMENT DEVICE", 17);
  drawCenteredText(session.isActive() ? "USB connected" : "waiting for USB", 34);
  drawCenteredText(deviceStatus.sensorReady ? "sensor : ready" : "sensor : error", 50);
  oled.display();
  displayScene = DisplayScene::IDLE_STATUS;
}

void drawActiveEmojiFrame() {
  if (!deviceStatus.oledReady || displaySleeping || !activeAnimation.frames ||
      activeAnimation.frameCount == 0) return;
  oled.clearDisplay();
  oled.drawBitmap(0, 0, activeAnimation.frames[animationFrameIndex],
                  HardwareConfig::OLED_WIDTH, HardwareConfig::OLED_HEIGHT,
                  SSD1306_WHITE);
  oled.display();
}

void selectEmoji(const EmojiAnimation &animation) {
  activeAnimation = animation;
  animationFrameIndex = 0;
  lastAnimationFrameAt = millis();
  displayScene = DisplayScene::IDLE_ANIMATION;
  drawActiveEmojiFrame();
}

void selectRandomEmoji(const EmojiAnimation *pool, size_t count) {
  if (count == 0) return;
  const size_t selected = static_cast<size_t>(random(0, static_cast<long>(count)));
  selectEmoji(pool[selected]);
}

void wakeIdleDisplay(bool touchWake);

void beginIdleTouch(uint32_t now) {
  lastActivityAt = now;
  if (displaySleeping) { wakeIdleDisplay(true); return; }
  if (suppressTouchReactionUntilLift || enrollmentUiActive || successScreenActive ||
      fingerprintMismatchSequenceActive) return;
  if (displayScene == DisplayScene::IDLE_ANIMATION) drawIdleStatus();
}

void finishIdleTouch(uint32_t now) {
  if (suppressTouchReactionUntilLift) {
    suppressTouchReactionUntilLift = false;
    lastActivityAt = now;
    return;
  }
  lastActivityAt = now;
}

void wakeIdleDisplay(bool touchWake = false) {
  if (!displaySleeping) return;
  if (touchWake) suppressTouchReactionUntilLift = true;
  displaySleeping = false;
  if (deviceStatus.oledReady) {
    oled.ssd1306_command(SSD1306_DISPLAYON);
    deviceStatus.displayAwake = true;
  }
  AtomicProtocol::wakeR503LedFeedback(finger);
  lastActivityAt = millis();
  drawIdleStatus();
}

void enterIdleSleep() {
  if (displaySleeping || enrollmentUiActive || successScreenActive ||
      deviceStatus.fingerPresent) return;
  if (deviceStatus.oledReady) {
    oled.ssd1306_command(SSD1306_DISPLAYOFF);
    deviceStatus.displayAwake = false;
  }
  AtomicProtocol::sleepR503LedFeedback(finger);
  displaySleeping = true;
  displayScene = DisplayScene::IDLE_STATUS;
}

void serviceSuccessScreenTimeout(uint32_t now) {
  if (!successScreenActive || now - successScreenStartedAt < 5000UL) return;
  successScreenActive = false;
  enrollmentUiActive = false;
  AtomicProtocol::setR503EnrollmentMode(finger, false);
  drawIdleStatus();
}

void serviceEmojiAnimation(uint32_t now) {
  if (displayScene != DisplayScene::IDLE_ANIMATION || !activeAnimation.frames ||
      activeAnimation.frameCount == 0 || now - lastAnimationFrameAt < 100UL) return;
  lastAnimationFrameAt = now;
  if (animationFrameIndex + 1U < activeAnimation.frameCount) {
    ++animationFrameIndex;
    drawActiveEmojiFrame();
    return;
  }
  selectRandomEmoji(IDLE_EMOJIS, sizeof(IDLE_EMOJIS) / sizeof(IDLE_EMOJIS[0]));
}

void serviceIdleUi(uint32_t now) {
  const bool usbConnected = session.isActive();
  if (usbConnected != lastUsbConnected) {
    lastUsbConnected = usbConnected;
    if (!displaySleeping && displayScene == DisplayScene::IDLE_STATUS &&
        !enrollmentUiActive && !successScreenActive &&
        !fingerprintMismatchSequenceActive) drawIdleStatus();
  }
  if (displaySleeping || enrollmentUiActive || successScreenActive ||
      fingerprintMismatchSequenceActive) return;
  if (!deviceStatus.fingerPresent && now - lastActivityAt >= 120000UL) {
    enterIdleSleep();
    return;
  }
  if (now - lastActivityAt >= 30000UL && displayScene == DisplayScene::IDLE_STATUS) {
    selectRandomEmoji(IDLE_EMOJIS, sizeof(IDLE_EMOJIS) / sizeof(IDLE_EMOJIS[0]));
  }
  serviceEmojiAnimation(now);
}

void noteDashboardActivity() {
  lastActivityAt = millis();
  if (displaySleeping) {
    wakeIdleDisplay();
    return;
  }
  if (!successScreenActive && !enrollmentUiActive &&
      displayScene == DisplayScene::IDLE_ANIMATION) drawIdleStatus();
}

void drawEnrollmentScreen(const char *state, const char *fingerPosition = "RIGHT_THUMB") {
  if (!deviceStatus.oledReady) return;
  const bool isLeftThumb = strcmp(fingerPosition, "LEFT_THUMB") == 0;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  // Status artwork uses the 32x32 monochrome assets in assets/oled/.
  const unsigned char *icon = epd_bitmap_start;
  if (strcmp(state, "prompt_first") == 0 || strcmp(state, "prompt_second") == 0) {
    icon = epd_bitmap_place_finger;
  } else if (strcmp(state, "lift_first") == 0 || strcmp(state, "remove_second") == 0) {
    icon = epd_bitmap_remove_finger;
  } else if (strcmp(state, "success") == 0) {
    icon = epd_bitmap_success;
  } else if (strcmp(state, "finger_not_match") == 0) {
    icon = epd_bitmap_warn;
  } else if (strcmp(state, "failed") == 0) {
    icon = epd_bitmap_failed;
  }
  oled.drawBitmap(48, 2, icon, 32, 32, SSD1306_WHITE);
  const char *line1 = "";
  const char *line2 = "";
  if (strcmp(state, "success") == 0) {
    successScreenActive = true;
    successScreenStartedAt = millis();
  } else {
    successScreenActive = false;
  }
  displayScene = DisplayScene::ENROLLMENT;
  if (strcmp(state, "started") == 0) line1 = "ENROLLMENT STARTED";
  else if (strcmp(state, "prompt_first") == 0) {
    line1 = isLeftThumb ? "PLACE YOUR LEFT" : "PLACE YOUR RIGHT";
    line2 = "THUMB";
  } else if (strcmp(state, "lift_first") == 0) {
    line1 = isLeftThumb ? "REMOVE YOUR LEFT" : "REMOVE YOUR RIGHT";
    line2 = "THUMB";
  } else if (strcmp(state, "prompt_second") == 0) {
    line1 = isLeftThumb ? "PLACE LEFT THUMB" : "PLACE RIGHT THUMB";
    line2 = "AGAIN";
  } else if (strcmp(state, "remove_second") == 0) {
    line1 = "REMOVE YOUR";
    line2 = "FINGER";
  } else if (strcmp(state, "success") == 0) {
    line1 = "ENROLLMENT SUCCESS";
  } else if (strcmp(state, "finger_not_match") == 0) {
    line1 = "FINGER NOT MATCH";
  } else if (strcmp(state, "failed") == 0) {
    line1 = "ENROLLMENT FAILED";
  } else {
    line1 = "A.T.O.M. READY";
  }
  int16_t x1 = 0, y1 = 0;
  uint16_t w1 = 0, h1 = 0;
  oled.getTextBounds(line1, 0, 0, &x1, &y1, &w1, &h1);
  oled.setCursor((128 - static_cast<int16_t>(w1)) / 2, line2[0] ? 40 : 44);
  oled.print(line1);
  if (line2[0]) {
    uint16_t w2 = 0, h2 = 0;
    oled.getTextBounds(line2, 0, 0, &x1, &y1, &w2, &h2);
    oled.setCursor((128 - static_cast<int16_t>(w2)) / 2, 54);
    oled.print(line2);
  }
  oled.display();
}

bool responseHasErrorCode(const String &line, const char *expectedCode) {
  JsonDocument response;
  if (deserializeJson(response, line) != DeserializationError::Ok) return false;
  return response["type"] == "response" && response["status"] == "error" &&
         response["data"]["code"] == expectedCode;
}

void serviceFingerprintMismatchSequence(uint32_t now) {
  if (!fingerprintMismatchSequenceActive) return;
  const uint32_t elapsed = now - fingerprintMismatchStartedAt;
  if (elapsed >= 2000UL && !fingerprintMismatchFailedScreenShown) {
    fingerprintMismatchFailedScreenShown = true;
    drawEnrollmentScreen("failed");
  }
  if (elapsed < 3000UL) return;
  fingerprintMismatchSequenceActive = false;
  enrollmentUiActive = false;
  AtomicProtocol::setR503EnrollmentMode(finger, false);
  drawIdleStatus();
}

bool handleEnrollmentUiCommand(const String &line, String &responseLine) {
  JsonDocument request;
  if (deserializeJson(request, line) != DeserializationError::Ok ||
      request["type"] != "command" || request["command"] != "ENROLL_UI_STATE")
    return false;
  const char *id = request["id"].is<const char *>() ? request["id"].as<const char *>() : nullptr;
  const char *state = request["data"]["state"].is<const char *>()
                          ? request["data"]["state"].as<const char *>() : nullptr;
  const char *fingerPosition = request["data"]["finger_position"].is<const char *>()
                          ? request["data"]["finger_position"].as<const char *>() : "RIGHT_THUMB";
  if (!id || !state || strlen(id) == 0 || strlen(id) > AtomicProtocol::MAX_COMMAND_ID_LENGTH ||
      (strcmp(fingerPosition, "RIGHT_THUMB") != 0 && strcmp(fingerPosition, "LEFT_THUMB") != 0)) {
    emitError("INVALID_DATA", line);
    return true;
  }
  if (!session.isActive()) {
    emitError("SESSION_NOT_READY", line);
    return true;
  }
  if (fingerprintMismatchSequenceActive) {
    emitError("ENROLLMENT_FAILURE_ACTIVE", line);
    return true;
  }
  const bool valid = strcmp(state, "started") == 0 ||
                     strcmp(state, "prompt_first") == 0 ||
                     strcmp(state, "lift_first") == 0 ||
                     strcmp(state, "prompt_second") == 0 ||
                     strcmp(state, "remove_second") == 0 ||
                     strcmp(state, "success") == 0 ||
                     strcmp(state, "ready") == 0;
  if (!valid) {
    emitError("INVALID_ENROLLMENT_UI_STATE", line);
    return true;
  }
  if (strcmp(state, "ready") == 0) {
    enrollmentUiActive = false;
    successScreenActive = false;
    AtomicProtocol::setR503EnrollmentMode(finger, false);
    drawIdleStatus();
  } else {
    drawEnrollmentScreen(state, fingerPosition);
  }
  JsonDocument response;
  response["type"] = "response";
  response["protocol"] = AtomicProtocol::PROTOCOL_VERSION;
  response["id"] = id;
  response["status"] = "ok";
  response["data"]["state"] = state;
  responseLine = "";
  serializeJson(response, responseLine);
  return true;
}

void processReceivedLine(const String &line) {
  if (line.length() == 0) return;
  noteDashboardActivity();
  if (successScreenActive && requestCommandIs(line, "ENROLL_PREPARE")) {
    emitError("SUCCESS_SCREEN_ACTIVE", line);
    return;
  }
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
      lastUsbConnected = true;
      AtomicProtocol::resetFingerprintCapture();
      events.resetSessionEvents();
      events.serviceHandshakeEvents(deviceStatus);
      if (!enrollmentUiActive && !successScreenActive) drawIdleStatus();
    }
    return;
  }

  String temporaryStateResponse;
  if (AtomicProtocol::handleTemporaryTemplateState(
          line, temporaryStateResponse, session.isActive())) {
    if (temporaryStateResponse.length() > 0) Serial.println(temporaryStateResponse);
    return;
  }

  String uiResponse;
  if (handleEnrollmentUiCommand(line, uiResponse)) {
    if (uiResponse.length() > 0) Serial.println(uiResponse);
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

  if (requestCommandIs(line, "ENROLL_PREPARE") && responseIsSuccessful(response)) {
    enrollmentUiActive = true;
    successScreenActive = false;
      AtomicProtocol::setR503EnrollmentMode(finger, true);
    drawEnrollmentScreen("started");
  }

  if (requestCommandIs(line, "ENROLL_COMMIT") && responseIsSuccessful(response)) {
    // The committed slot is now tracked independently in NVS. Release the
    // active capture preparation so the next finger can reserve another slot.
    AtomicProtocol::resetFingerprintCapture();
    AtomicProtocol::resetEnrollmentPreparation();
  }
  if (requestCommandIs(line, "ENROLL_COMMIT") &&
      responseHasErrorCode(response, "FINGERPRINTS_DO_NOT_MATCH")) {
    // createModel() failed before temporary persistence. Reset only volatile state.
    AtomicProtocol::resetFingerprintCapture();
    AtomicProtocol::resetEnrollmentPreparation();
    enrollmentUiActive = true;
    successScreenActive = false;
    fingerprintMismatchSequenceActive = true;
    fingerprintMismatchFailedScreenShown = false;
    fingerprintMismatchStartedAt = millis();
    drawEnrollmentScreen("finger_not_match");
    AtomicProtocol::showR503LedFailure(finger, millis());
  }
  if (requestCommandIs(line, "ENROLL_DELETE_TEMPORARY") && responseIsSuccessful(response)) {
    AtomicProtocol::resetFingerprintCapture();
    AtomicProtocol::showR503LedResult(finger, true, false, millis());
  }

  if ((requestCommandIs(line, "ENROLL_CANCEL") ||
       requestCommandIs(line, "ENROLL_PREPARE")) &&
      responseIsSuccessful(response)) {
    AtomicProtocol::resetFingerprintCapture();
  }
  if (requestCommandIs(line, "ENROLL_CANCEL") && responseIsSuccessful(response)) {
    enrollmentUiActive = false;
    successScreenActive = false;
  }

  const bool ledFeedbackCommand =
      requestCommandIs(line, "ENROLL_CANCEL");
  if (ledFeedbackCommand) {
    AtomicProtocol::showR503LedResult(
        finger, responseIsSuccessful(response),
        requestCommandIs(line, "ENROLL_CANCEL"), millis());
  }

  if (response.length() > 0) Serial.println(response);

  if (session.activateAfterSuccessfulHello(line, response)) {
    // Keep a pending temporary-template slot available for post-reconnect cleanup.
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
  if (!enrollmentUiActive && !successScreenActive) drawIdleStatus();
  AtomicProtocol::resetTemplateExportCache();
  usbAbsenceTiming = false;
  // Do not discard the temporary slot reservation on USB detach: if SQL has
  // already committed, the host must be able to reconnect and retry cleanup.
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
  if (displaySleeping) AtomicProtocol::sleepR503LedFeedback(finger);
}

void initializeHardware() {
  Wire.begin(Pins::OLED_SDA, Pins::OLED_SCL);
  deviceStatus.oledReady = oled.begin(SSD1306_SWITCHCAPVCC, HardwareConfig::OLED_I2C_ADDRESS);
  deviceStatus.displayAwake = deviceStatus.oledReady;
  if (deviceStatus.oledReady) {
    oled.clearDisplay();
    oled.drawBitmap(0, 0, epd_bitmap_boot_logo,
                    HardwareConfig::OLED_WIDTH, HardwareConfig::OLED_HEIGHT,
                    SSD1306_WHITE);
    oled.display();
    delay(1200);
  }

  FingerSerial.begin(HardwareConfig::R503_BAUD, SERIAL_8N1, Pins::R503_RX, Pins::R503_TX);
  finger.begin(HardwareConfig::R503_BAUD);
  deviceStatus.sensorReady =
      finger.verifyPassword() && finger.getParameters() == FINGERPRINT_OK;

  pinMode(Pins::R503_WAKEUP, INPUT_PULLUP);
  deviceStatus.wakeupPinLow = (digitalRead(Pins::R503_WAKEUP) == LOW);
  AtomicProtocol::beginR503LedFeedback(finger, deviceStatus.sensorReady);

  lastUsbConnected = HWCDC::isPlugged();
  lastActivityAt = millis();
  displaySleeping = false;
  if (deviceStatus.oledReady) drawIdleStatus();
}

// getImage() only checks the temporary image buffer. It does not access stored
// templates and does not create, search, load, store, or delete them.
void pollFingerPresence() {
  const uint32_t now = millis();
  deviceStatus.wakeupPinLow = (digitalRead(Pins::R503_WAKEUP) == LOW);
  if (displaySleeping && deviceStatus.wakeupPinLow) wakeIdleDisplay(true);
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
  const bool previousPresent = deviceStatus.fingerPresent;
  const bool currentPresent = (result == FINGERPRINT_OK);
  deviceStatus.fingerStateKnown = true;
  deviceStatus.fingerPresent = currentPresent;
  if (currentPresent && !previousPresent) beginIdleTouch(now);
  if (!currentPresent && previousPresent) finishIdleTouch(now);
  else if (!currentPresent && suppressTouchReactionUntilLift) {
    // Clear wake suppression even if the first post-wake image poll missed the held finger.
    suppressTouchReactionUntilLift = false;
    lastActivityAt = now;
  }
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
  randomSeed(static_cast<unsigned long>(esp_random()));
  lastActivityAt = millis();
  AtomicProtocol::restoreTemporaryTemplateRecoveryState();
}

void loop() {
  handleUsbConnectionState();
  pollUsbSerial();
  pollFingerPresence();
  const uint32_t now = millis();
  serviceSuccessScreenTimeout(now);
  serviceFingerprintMismatchSequence(now);
  serviceIdleUi(now);
  events.serviceFingerEvents(session.isActive());
  delay(2);
}
