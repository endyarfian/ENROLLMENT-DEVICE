#include <Arduino.h>
#include <Adafruit_Fingerprint.h>
#include "pin_config.h"

HardwareSerial FingerSerial(1);
Adafruit_Fingerprint finger(&FingerSerial);

bool ready = false;
uint16_t sensorCapacity = 0;

void printParameters() {
  uint8_t r = finger.getParameters();
  if (r != FINGERPRINT_OK) {
    Serial.printf("PARAMETERS: FAIL code=%u\n", r);
    ready = false;
    return;
  }

  sensorCapacity = finger.capacity;
  Serial.printf(
      "PARAMETERS: OK status=0x%04X system_id=0x%04X capacity=%u "
      "security=%u packet_len=%u baud=%lu\n",
      finger.status_reg,
      finger.system_id,
      finger.capacity,
      finger.security_level,
      finger.packet_len,
      static_cast<unsigned long>(finger.baud_rate));
}

bool refreshTemplateCount(uint16_t &count) {
  uint8_t r = finger.getTemplateCount();
  if (r != FINGERPRINT_OK) {
    Serial.printf("COUNT_FAIL: code=%u\n", r);
    return false;
  }
  count = finger.templateCount;
  Serial.printf("TEMPLATE_COUNT: %u\n", count);
  return true;
}

uint8_t waitImage(const char *prompt) {
  Serial.println(prompt);
  uint32_t start = millis();

  while (millis() - start < 15000) {
    uint8_t r = finger.getImage();
    if (r == FINGERPRINT_OK) return r;
    if (r != FINGERPRINT_NOFINGER) {
      Serial.printf("IMAGE_ERROR: code=%u\n", r);
      return r;
    }
    delay(100);
  }

  Serial.println("IMAGE_TIMEOUT");
  return 0xFF;
}

void enrollAt(uint16_t slot) {
  if (!ready || sensorCapacity == 0) {
    Serial.println("P2_RESULT: FAIL sensor_not_ready_or_capacity_unknown");
    return;
  }

  if (slot < 1 || slot > sensorCapacity) {
    Serial.printf("ERROR: slot_out_of_range valid=1..%u\n", sensorCapacity);
    return;
  }

  // R503 returns confirmation code 0x0C when LoadChar cannot read a
  // template or the template is invalid. It is NOT a reliable indication
  // that a slot is occupied or empty. For this safe P2 test, enrollment is
  // permitted only when the sensor reports that the entire database is empty.
  uint16_t count = 0;
  if (!refreshTemplateCount(count)) {
    Serial.println("ABORT: COUNT_UNAVAILABLE; no write attempted");
    return;
  }
  if (count != 0) {
    Serial.println("ABORT: DATABASE_NOT_EMPTY; slot map required; no write attempted");
    return;
  }

  Serial.printf("DATABASE_EMPTY: confirmed; target_slot=%u\n", slot);
  Serial.println("WARNING: this test writes ONE new template to the requested slot.");

  if (waitImage("P2: Place finger (1/2)") != FINGERPRINT_OK) {
    Serial.println("P2_RESULT: FAIL first_capture");
    return;
  }

  uint8_t r = finger.image2Tz(1);
  if (r != FINGERPRINT_OK) {
    Serial.printf("CONVERT_1_FAIL: code=%u\n", r);
    return;
  }
  Serial.println("CONVERT_1: OK");

  Serial.println("Lift finger completely...");
  delay(1800);

  if (waitImage("P2: Place SAME finger again (2/2)") != FINGERPRINT_OK) {
    Serial.println("P2_RESULT: FAIL second_capture");
    return;
  }

  r = finger.image2Tz(2);
  if (r != FINGERPRINT_OK) {
    Serial.printf("CONVERT_2_FAIL: code=%u\n", r);
    return;
  }
  Serial.println("CONVERT_2: OK");

  r = finger.createModel();
  if (r != FINGERPRINT_OK) {
    Serial.printf("CREATE_MODEL_FAIL: code=%u\n", r);
    return;
  }
  Serial.println("CREATE_MODEL: OK");

  r = finger.storeModel(slot);
  if (r == FINGERPRINT_OK) {
    Serial.printf("P2_RESULT: PASS stored_slot=%u\n", slot);
  } else {
    Serial.printf("P2_RESULT: FAIL store_code=%u\n", r);
  }

  uint16_t finalCount = 0;
  refreshTemplateCount(finalCount);
}

void printHelp() {
  Serial.println("Commands: HELP | INFO | COUNT | ENROLL <slot>");
}

void setup() {
  Serial.begin(HardwareConfig::USB_BAUD);

  // Give the native USB CDC monitor time to attach so the boot report
  // is visible when this test firmware is used interactively.
  uint32_t serialWaitStart = millis();
  while (!Serial && millis() - serialWaitStart < 8000) {
    delay(10);
  }
  delay(150);

  FingerSerial.begin(
      HardwareConfig::R503_BAUD,
      SERIAL_8N1,
      Pins::R503_RX,
      Pins::R503_TX);
  finger.begin(HardwareConfig::R503_BAUD);

  Serial.println();
  Serial.println("P2 LOCAL ENROLLMENT TEST");

  if (!finger.verifyPassword()) {
    Serial.println("R503: FAIL password_or_uart");
    printHelp();
    return;
  }

  Serial.println("R503: OK");
  printParameters();
  if (sensorCapacity == 0) {
    Serial.println("R503: FAIL invalid_capacity");
    printHelp();
    return;
  }

  ready = true;
  uint16_t count = 0;
  refreshTemplateCount(count);
  printHelp();
  Serial.println("Safety: enrollment is allowed only when TEMPLATE_COUNT is 0.");
  Serial.println("This test does not delete templates.");
}

void loop() {
  if (!Serial.available()) return;

  String command = Serial.readStringUntil('\n');
  command.trim();
  command.toUpperCase();

  if (command.length() == 0) return;

  if (command == "HELP") {
    printHelp();
  } else if (command == "INFO") {
    Serial.printf("R503=%s capacity=%u ready=%s\n",
                  ready ? "OK" : "FAIL",
                  sensorCapacity,
                  ready ? "yes" : "no");
    if (ready) printParameters();
  } else if (command == "COUNT") {
    if (!ready) {
      Serial.println("ERROR: sensor_not_ready");
    } else {
      uint16_t count = 0;
      refreshTemplateCount(count);
    }
  } else if (command.startsWith("ENROLL ")) {
    if (!ready) {
      Serial.println("P2_RESULT: FAIL sensor_not_ready");
      return;
    }
    String slotText = command.substring(7);
    slotText.trim();
    if (slotText.length() == 0) {
      Serial.println("ERROR: missing_slot");
      return;
    }
    for (size_t i = 0; i < slotText.length(); ++i) {
      if (!isDigit(slotText[i])) {
        Serial.println("ERROR: slot_must_be_numeric");
        return;
      }
    }
    unsigned long parsedSlot = slotText.toInt();
    if (parsedSlot > 65535UL) {
      Serial.println("ERROR: slot_out_of_range");
      return;
    }
    enrollAt(static_cast<uint16_t>(parsedSlot));
  } else {
    Serial.println("ERROR: unknown_command");
    printHelp();
  }
}
