// P5 - Enrollment UI / host-command smoke test
// Revision: responsive single-touch wake
// Wake paths: GPIO6 FALLING IRQ, GPIO6 level polling, and R503 getImage()
// fallback while the OLED is sleeping.
//
// No fingerprint template is written, searched or deleted in this stage.

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Fingerprint.h>
#include "pin_config.h"

HardwareSerial FingerSerial(1);
Adafruit_Fingerprint finger(&FingerSerial);
Adafruit_SSD1306 oled(HardwareConfig::OLED_WIDTH, HardwareConfig::OLED_HEIGHT, &Wire, -1);

constexpr uint32_t P5_DISPLAY_SLEEP_MS = 30UL * 1000UL;
constexpr uint32_t TOUCH_DEBOUNCE_MS = 150;
constexpr uint32_t SENSOR_POLL_MS = 150;
constexpr uint32_t SLEEP_HEARTBEAT_MS = 5000;

volatile bool touchIrqLatched = false;
volatile uint32_t touchIrqCount = 0;
portMUX_TYPE touchMux = portMUX_INITIALIZER_UNLOCKED;

bool oledOK = false;
bool sensorReady = false;
bool displaySleeping = false;
bool pinWasLow = false;
bool anyTouchYet = false;

uint32_t lastTouchAt = 0;
uint32_t activityAt = 0;
uint32_t lastSensorPollAt = 0;
uint32_t lastHeartbeatAt = 0;
uint32_t sensorPollCount = 0;
uint8_t lastSensorCode = 0xFE;

String screenLine1;
String screenLine2;
String rxLine;

// ---------------------------------------------------------------- IRQ helpers

void IRAM_ATTR touchISR() {
  portENTER_CRITICAL_ISR(&touchMux);
  touchIrqLatched = true;
  touchIrqCount = touchIrqCount + 1;
  portEXIT_CRITICAL_ISR(&touchMux);
}

void takeTouchIrq(bool &latched, uint32_t &count) {
  portENTER_CRITICAL(&touchMux);
  latched = touchIrqLatched;
  touchIrqLatched = false;
  count = touchIrqCount;
  portEXIT_CRITICAL(&touchMux);
}

uint32_t getTouchIrqCount() {
  uint32_t count;
  portENTER_CRITICAL(&touchMux);
  count = touchIrqCount;
  portEXIT_CRITICAL(&touchMux);
  return count;
}

// ---------------------------------------------------------------- display

void renderScreen() {
  if (!oledOK) return;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.println(screenLine1);
  oled.println(screenLine2);
  oled.display();
}

void showText(const String &a, const String &b = "") {
  screenLine1 = a;
  screenLine2 = b;
  if (displaySleeping) return;
  renderScreen();
}

bool wakeDisplay() {
  activityAt = millis();
  if (!displaySleeping) return false;

  displaySleeping = false;
  if (oledOK) {
    renderScreen();
    oled.ssd1306_command(SSD1306_DISPLAYON);
  }
  Serial.println("ENROLL/1 EVENT display_wake");
  return true;
}

void sleepDisplay() {
  if (!oledOK || displaySleeping) return;
  oled.ssd1306_command(SSD1306_DISPLAYOFF);
  displaySleeping = true;
  Serial.println("ENROLL/1 EVENT display_sleep");
}

// ---------------------------------------------------------------- touch

bool acceptTouch() {
  const uint32_t now = millis();
  if (anyTouchYet && (now - lastTouchAt) < TOUCH_DEBOUNCE_MS) {
    return false;
  }
  anyTouchYet = true;
  lastTouchAt = now;
  return true;
}

bool detectGpioTouch(const char *&source) {
  bool irq = false;
  uint32_t irqCountSnapshot = 0;
  takeTouchIrq(irq, irqCountSnapshot);

  const bool pinLow = (digitalRead(Pins::R503_WAKEUP) == LOW);
  const bool polledEdge = pinLow && !pinWasLow;

  if (pinLow != pinWasLow) {
    Serial.printf("ENROLL/1 DIAG wakeup_gpio6=%s irq_count=%lu sleeping=%s\n",
                  pinLow ? "LOW" : "HIGH",
                  (unsigned long)irqCountSnapshot,
                  displaySleeping ? "yes" : "no");
  }
  pinWasLow = pinLow;

  if (pinLow) activityAt = millis();
  if (!irq && !polledEdge) return false;
  if (!acceptTouch()) return false;

  source = (irq && polledEdge) ? "irq+poll" : (irq ? "irq" : "poll");
  return true;
}

// R503 image capture is used only as a fallback while the OLED sleeps.
// It does not create, search, store, or delete a fingerprint template.
bool detectSensorTouch(const char *&source) {
  if (!displaySleeping || !sensorReady) return false;

  const uint32_t now = millis();
  if (now - lastSensorPollAt < SENSOR_POLL_MS) return false;
  lastSensorPollAt = now;

  lastSensorCode = finger.getImage();
  sensorPollCount++;

  if (lastSensorCode != FINGERPRINT_OK) return false;
  if (!acceptTouch()) return false;

  source = "sensor";
  return true;
}

// ---------------------------------------------------------------- host commands

void processCommand(String s) {
  s.trim();
  if (!s.startsWith("ENROLL/1 ")) return;

  String cmd = s.substring(9);
  cmd.trim();
  cmd.toUpperCase();

  wakeDisplay();

  if (cmd == "PING") {
    Serial.println("ENROLL/1 PONG");
  } else if (cmd == "INFO") {
    Serial.printf("ENROLL/1 INFO oled=%s r503=%s sleep=%s wakeup=%s irq_count=%lu\n",
                  oledOK ? "ok" : "error",
                  sensorReady ? "ok" : "error",
                  displaySleeping ? "yes" : "no",
                  digitalRead(Pins::R503_WAKEUP) == LOW ? "low" : "high",
                  (unsigned long)getTouchIrqCount());
  } else if (cmd == "START_ENROLLMENT") {
    showText("Enrollment started", "Follow dashboard");
    Serial.println("ENROLL/1 ACK START_ENROLLMENT");
    Serial.println("ENROLL/1 EVENT prompt=PLACE_FINGER");
  } else if (cmd == "PROMPT PLACE_FINGER") {
    showText("Tempelkan jari");
    Serial.println("ENROLL/1 ACK PROMPT");
  } else if (cmd == "PROMPT PLACE_AGAIN") {
    showText("Angkat, lalu", "tempelkan lagi");
    Serial.println("ENROLL/1 ACK PROMPT");
  } else if (cmd == "PROMPT SUCCESS") {
    showText("Enrollment", "berhasil");
    Serial.println("ENROLL/1 ACK PROMPT");
  } else if (cmd == "PROMPT FAILED") {
    showText("Enrollment gagal", "Coba lagi");
    Serial.println("ENROLL/1 ACK PROMPT");
  } else if (cmd == "END_ENROLLMENT") {
    showText("Siap", "Menunggu dashboard");
    Serial.println("ENROLL/1 ACK END_ENROLLMENT");
  } else if (cmd == "COUNT") {
    const uint8_t r = finger.getTemplateCount();
    if (r == FINGERPRINT_OK) {
      Serial.printf("ENROLL/1 COUNT value=%u\n", finger.templateCount);
    } else {
      Serial.printf("ENROLL/1 ERROR code=%u\n", r);
    }
  } else {
    Serial.println("ENROLL/1 ERROR unknown_command");
  }
}

void pollUsbConsole() {
  while (Serial.available()) {
    const char c = static_cast<char>(Serial.read());
    if (c == '\n' || c == '\r') {
      if (rxLine.length()) {
        processCommand(rxLine);
        rxLine = "";
      }
    } else if (rxLine.length() < 120) {
      rxLine += c;
    } else {
      rxLine = "";
      Serial.println("ENROLL/1 ERROR line_too_long");
    }
  }
}

// ---------------------------------------------------------------- setup / loop

void setup() {
  Serial.begin(HardwareConfig::USB_BAUD);

  const uint32_t serialWaitStart = millis();
  while (!Serial && millis() - serialWaitStart < 8000UL) {
    delay(10);
  }
  delay(150);

  Serial.println();
  Serial.println("P5 ENROLLMENT UI / HOST COMMAND TEST");
  Serial.println("USB_SERIAL: READY");

  Wire.begin(Pins::OLED_SDA, Pins::OLED_SCL);
  oledOK = oled.begin(SSD1306_SWITCHCAPVCC, HardwareConfig::OLED_I2C_ADDRESS);

  FingerSerial.begin(HardwareConfig::R503_BAUD, SERIAL_8N1,
                     Pins::R503_RX, Pins::R503_TX);
  finger.begin(HardwareConfig::R503_BAUD);
  sensorReady = finger.verifyPassword();

  pinMode(Pins::R503_WAKEUP, INPUT_PULLUP);
  pinWasLow = (digitalRead(Pins::R503_WAKEUP) == LOW);

  portENTER_CRITICAL(&touchMux);
  touchIrqLatched = false;
  touchIrqCount = 0;
  portEXIT_CRITICAL(&touchMux);

  attachInterrupt(digitalPinToInterrupt(Pins::R503_WAKEUP), touchISR, FALLING);

  showText("P5 System test", "Waiting dashboard");
  activityAt = millis();

  Serial.printf("OLED: %s\n", oledOK ? "OK" : "FAIL");
  Serial.printf("R503: %s\n", sensorReady ? "OK" : "FAIL");
  Serial.printf("R503_WAKEUP: GPIO%u initial=%s\n",
                Pins::R503_WAKEUP, pinWasLow ? "LOW" : "HIGH");
  Serial.println("ENROLL/1 READY version=1.0 stage=P5");
  Serial.println("Commands: ENROLL/1 PING | INFO | START_ENROLLMENT | PROMPT PLACE_FINGER | PROMPT PLACE_AGAIN | PROMPT SUCCESS | PROMPT FAILED | END_ENROLLMENT | COUNT");
  Serial.printf("Wake: R503 touch via FALLING IRQ + GPIO polling + sensor getImage() fallback; display sleep after %lu s idle.\n",
                (unsigned long)(P5_DISPLAY_SLEEP_MS / 1000UL));
  Serial.println("Safety: simulation only; no fingerprint template writes.");
}

void loop() {
  pollUsbConsole();

  const char *source = "";
  bool touched = detectGpioTouch(source);
  if (!touched) touched = detectSensorTouch(source);

  if (touched) {
    const bool wasAsleep = wakeDisplay();
    Serial.println("ENROLL/1 EVENT touch_detected");
    Serial.printf("ENROLL/1 DIAG touch source=%s woke=%s irq_count=%lu\n",
                  source, wasAsleep ? "yes" : "no",
                  (unsigned long)getTouchIrqCount());
    showText("Finger detected", "Dashboard controls");
  }

  if (oledOK && !displaySleeping && !pinWasLow &&
      (millis() - activityAt) >= P5_DISPLAY_SLEEP_MS) {
    sleepDisplay();
  }

  if (displaySleeping && (millis() - lastHeartbeatAt) >= SLEEP_HEARTBEAT_MS) {
    lastHeartbeatAt = millis();
    Serial.printf("ENROLL/1 DIAG sleeping gpio6=%s irq_count=%lu sensor_polls=%lu last_getimage=0x%02X\n",
                  digitalRead(Pins::R503_WAKEUP) == LOW ? "LOW" : "HIGH",
                  (unsigned long)getTouchIrqCount(),
                  (unsigned long)sensorPollCount,
                  lastSensorCode);
  }

  delay(2);
}
