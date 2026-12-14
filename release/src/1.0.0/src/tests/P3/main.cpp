#include <Arduino.h>
#include <Adafruit_Fingerprint.h>
#include "pin_config.h"

HardwareSerial FingerSerial(1);
Adafruit_Fingerprint finger(&FingerSerial);

static constexpr uint16_t EXPECTED_TEST_SLOT = 1;
bool ready = false;

bool readTemplateCount(uint16_t &count) {
  uint8_t result = finger.getTemplateCount();
  if (result != FINGERPRINT_OK) {
    Serial.printf("COUNT_FAIL: %u\n", result);
    return false;
  }
  count = finger.templateCount;
  return true;
}

void verifyFingerprint() {
  if (!ready) {
    Serial.println("P3_RESULT: FAIL sensor_not_ready");
    return;
  }

  uint16_t countBefore = 0;
  if (!readTemplateCount(countBefore)) {
    Serial.println("P3_RESULT: FAIL count_before_unavailable");
    return;
  }
  Serial.printf("COUNT_BEFORE: %u\n", countBefore);
  Serial.println("P3: Place one finger and hold still...");

  uint8_t result;
  const uint32_t startedAt = millis();
  do {
    result = finger.getImage();
    if (result == FINGERPRINT_NOFINGER) delay(80);
  } while (result == FINGERPRINT_NOFINGER && millis() - startedAt < 15000UL);

  if (result != FINGERPRINT_OK) {
    Serial.printf("IMAGE_FAIL: %u\n", result);
    uint16_t countAfter = 0;
    if (readTemplateCount(countAfter)) {
      Serial.printf("COUNT_AFTER: %u\n", countAfter);
      Serial.println(countAfter == countBefore
                         ? "TEMPLATE_COUNT_CHECK: PASS"
                         : "TEMPLATE_COUNT_CHECK: FAIL");
    }
    Serial.println("P3_RESULT: FAIL image_capture");
    return;
  }

  result = finger.image2Tz(1);
  if (result != FINGERPRINT_OK) {
    Serial.printf("CONVERT_FAIL: %u\n", result);
    uint16_t countAfter = 0;
    if (readTemplateCount(countAfter)) {
      Serial.printf("COUNT_AFTER: %u\n", countAfter);
      Serial.println(countAfter == countBefore
                         ? "TEMPLATE_COUNT_CHECK: PASS"
                         : "TEMPLATE_COUNT_CHECK: FAIL");
    }
    Serial.println("P3_RESULT: FAIL feature_conversion");
    return;
  }

  // R503 rejects the Adafruit high-speed search command (0x1B) with 0xFC.
  // Use the standard Search command (0x04), searching the full library from slot 1.
  Serial.println("SEARCH_METHOD: STANDARD (0x04)");
  result = finger.fingerSearch(1);
  uint16_t countAfter = 0;
  const bool countReadable = readTemplateCount(countAfter);
  if (countReadable) {
    Serial.printf("COUNT_AFTER: %u\n", countAfter);
    Serial.println(countAfter == countBefore
                       ? "TEMPLATE_COUNT_CHECK: PASS"
                       : "TEMPLATE_COUNT_CHECK: FAIL");
  }

  if (result == FINGERPRINT_OK) {
    Serial.printf("MATCH: slot=%u confidence=%u\n",
                  finger.fingerID, finger.confidence);
    const bool expectedSlot = finger.fingerID == EXPECTED_TEST_SLOT;
    Serial.printf("EXPECTED_SLOT_CHECK: %s (expected=%u)\n",
                  expectedSlot ? "PASS" : "FAIL", EXPECTED_TEST_SLOT);
    if (expectedSlot && countReadable && countAfter == countBefore) {
      Serial.println("P3_RESULT: MATCH_PASS");
    } else {
      Serial.println("P3_RESULT: FAIL unexpected_slot_or_count_change");
    }
  } else if (result == FINGERPRINT_NOTFOUND) {
    Serial.println("MATCH: NOT_FOUND");
    if (countReadable && countAfter == countBefore) {
      Serial.println("P3_RESULT: NO_MATCH (expected for an unregistered finger)");
    } else {
      Serial.println("P3_RESULT: FAIL count_changed_or_unavailable");
    }
  } else {
    Serial.printf("SEARCH_FAIL: %u (0x%02X)\n", result, result);
    Serial.println("P3_RESULT: FAIL search_error");
  }
}

void printHelp() {
  Serial.println("Commands: VERIFY | COUNT | HELP");
  Serial.println("Safety: read-only; no enroll, delete, or overwrite commands.");
}

void setup() {
  Serial.begin(HardwareConfig::USB_BAUD);

  // Match the proven P2 startup sequence: allow native USB CDC to attach
  // before printing the boot report. The timeout keeps standalone boot finite.
  const uint32_t serialWaitStart = millis();
  while (!Serial && millis() - serialWaitStart < 8000UL) {
    delay(10);
  }
  delay(150);

  Serial.println();
  Serial.println("P3 FINGERPRINT VERIFICATION TEST — READ ONLY");
  Serial.println("USB_SERIAL: READY");
  Serial.printf("EXPECTED_REGISTERED_SLOT: %u\n", EXPECTED_TEST_SLOT);

  FingerSerial.begin(HardwareConfig::R503_BAUD, SERIAL_8N1,
                     Pins::R503_RX, Pins::R503_TX);
  finger.begin(HardwareConfig::R503_BAUD);

  Serial.println("R503: CHECKING");
  ready = finger.verifyPassword();
  Serial.printf("R503: %s\n", ready ? "OK" : "FAIL");

  if (ready) {
    uint16_t count = 0;
    if (readTemplateCount(count)) {
      Serial.printf("TEMPLATE_COUNT: %u\n", count);
    } else {
      Serial.println("TEMPLATE_COUNT: UNAVAILABLE");
    }
  } else {
    Serial.println("TEMPLATE_COUNT: NOT_CHECKED");
  }

  printHelp();
}

void loop() {
  if (!Serial.available()) return;

  String command = Serial.readStringUntil('\n');
  command.trim();
  command.toUpperCase();

  if (command == "HELP") {
    printHelp();
  } else if (command == "VERIFY") {
    verifyFingerprint();
  } else if (command == "COUNT") {
    uint16_t count = 0;
    if (ready && readTemplateCount(count)) {
      Serial.printf("TEMPLATE_COUNT: %u\n", count);
    } else if (!ready) {
      Serial.println("ERROR: sensor_not_ready");
    }
  } else if (command.length()) {
    Serial.println("ERROR: unknown_command");
    printHelp();
  }
}
