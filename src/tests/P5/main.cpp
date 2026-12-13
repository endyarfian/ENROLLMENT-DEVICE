// P5 - Enrollment UI / host-command smoke test
// Revision: single-touch wake (IRQ latch + level polling + redraw on wake)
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

// P5-only test timeout. Production baseline stays in HardwareConfig::DISPLAY_SLEEP_MS.
constexpr uint32_t P5_DISPLAY_SLEEP_MS = 30UL * 1000UL;

// One physical touch must produce exactly one event, even if the sensor
// signal bounces or both the interrupt and the polling path see it.
constexpr uint32_t TOUCH_DEBOUNCE_MS = 150;

// Always (awake or asleep) also ask the R503 itself whether a finger is on
// the sensor. This works even if the WAKEUP pin signal never reaches GPIO6.
constexpr uint32_t SENSOR_POLL_MS = 150;
constexpr uint32_t SLEEP_HEARTBEAT_MS = 5000;

// ---------------------------------------------------------------- state

volatile bool touchIrqLatched = false;   // set in ISR, cleared in loop()
volatile uint32_t touchIrqCount = 0;

bool oledOK = false;
bool sensorReady = false;
bool displaySleeping = false;

bool pinWasLow = false;                  // last sampled GPIO6 level
bool anyTouchYet = false;
uint32_t lastTouchAt = 0;
uint32_t activityAt = 0;

uint32_t lastSensorPollAt = 0;
uint32_t lastHeartbeatAt = 0;
uint32_t sensorPollCount = 0;
uint8_t lastSensorCode = 0xFE;           // last getImage() result (0x02 = no finger)
bool sensorFingerPresent = false;        // finger currently on the sensor (per getImage)

String screenLine1;                      // last text requested for the OLED,
String screenLine2;                      // redrawn on wake
String rxLine;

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

// Always remember the text; only touch the panel if it is awake.
void showText(const String &a, const String &b = "") {
  screenLine1 = a;
  screenLine2 = b;
  if (displaySleeping) return;
  renderScreen();
}

// Returns true if the display was asleep and has just been woken.
bool wakeDisplay() {
  activityAt = millis();
  if (!displaySleeping) return false;

  displaySleeping = false;
  if (oledOK) {
    renderScreen();                              // restore content first
    oled.ssd1306_command(SSD1306_DISPLAYON);     // then switch the panel on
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

// Shared debounce: one physical touch -> one event, whichever path saw it.
bool acceptTouch() {
  const uint32_t now = millis();
  if (anyTouchYet && (now - lastTouchAt) < TOUCH_DEBOUNCE_MS) return false;
  anyTouchYet = true;
  lastTouchAt = now;
  return true;
}

void IRAM_ATTR touchISR() {
  // Latch only. All real work happens in loop().
  touchIrqLatched = true;
  touchIrqCount++;
}

// Detects one touch from either path:
//   - the FALLING-edge interrupt latch (catches very short pulses), or
//   - a HIGH -> LOW transition seen by polling (catches a missed edge).
// While the finger rests on the sensor (pin LOW) the display is kept awake.
bool detectTouch(const char *&source) {
  bool irq = false;
  noInterrupts();
  irq = touchIrqLatched;
  touchIrqLatched = false;
  interrupts();

  const bool pinLow = (digitalRead(Pins::R503_WAKEUP) == LOW);
  const bool polledEdge = pinLow && !pinWasLow;

  if (pinLow != pinWasLow) {
    Serial.printf("ENROLL/1 DIAG wakeup_gpio6=%s irq_count=%lu sleeping=%s\n",
                  pinLow ? "LOW" : "HIGH",
                  (unsigned long)touchIrqCount,
                  displaySleeping ? "yes" : "no");
  }
  pinWasLow = pinLow;

  if (pinLow) activityAt = millis();

  if (!irq && !polledEdge) return false;

  if (!acceptTouch()) return false;

  source = (irq && polledEdge) ? "irq+poll" : (irq ? "irq" : "poll");
  return true;
}

// Sensor-side touch detection, awake or asleep: ask the R503 over UART whether
// a finger is present. getImage() == FINGERPRINT_OK means a finger was seen;
// 0x02 means no finger. Independent of the WAKEUP pin.
// A touch is the transition "no finger" -> "finger", so a finger resting on the
// sensor gives one event, not one per poll. A resting finger also keeps the
// display awake.
bool detectSensorTouch(const char *&source) {
  if (!sensorReady) return false;

  const uint32_t now = millis();
  if (now - lastSensorPollAt < SENSOR_POLL_MS) return false;
  lastSensorPollAt = now;

  lastSensorCode = finger.getImage();
  sensorPollCount++;

  const bool present = (lastSensorCode == FINGERPRINT_OK);
  const bool newTouch = present && !sensorFingerPresent;
  sensorFingerPresent = present;

  if (present) activityAt = millis();
  if (!newTouch) return false;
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

  wakeDisplay();   // any valid host command wakes the display

  if (cmd == "PING") {
    Serial.println("ENROLL/1 PONG");
  } else if (cmd == "INFO") {
    Serial.printf("ENROLL/1 INFO oled=%s r503=%s sleep=%s wakeup=%s irq_count=%lu\n",
                  oledOK ? "ok" : "error",
                  sensorReady ? "ok" : "error",
                  displaySleeping ? "yes" : "no",
                  digitalRead(Pins::R503_WAKEUP) == LOW ? "low" : "high",
                  (unsigned long)touchIrqCount);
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

  // Native USB CDC startup sequence proven in P3/P4.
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
  attachInterrupt(digitalPinToInterrupt(Pins::R503_WAKEUP), touchISR, FALLING);
  touchIrqLatched = false;   // drop anything latched during init

  showText("P5 System test", "Waiting dashboard");
  activityAt = millis();

  Serial.printf("OLED: %s\n", oledOK ? "OK" : "FAIL");
  Serial.printf("R503: %s\n", sensorReady ? "OK" : "FAIL");
  Serial.printf("R503_WAKEUP: GPIO%u initial=%s\n",
                Pins::R503_WAKEUP, pinWasLow ? "LOW" : "HIGH");
  Serial.println("ENROLL/1 READY version=1.0 stage=P5");
  Serial.println("Commands: ENROLL/1 PING | INFO | START_ENROLLMENT | PROMPT PLACE_FINGER | PROMPT PLACE_AGAIN | PROMPT SUCCESS | PROMPT FAILED | END_ENROLLMENT | COUNT");
  Serial.printf("Wake: R503 touch via FALLING IRQ + level polling + sensor getImage() fallback; display sleep after %lu s idle.\n",
                (unsigned long)(P5_DISPLAY_SLEEP_MS / 1000UL));
  Serial.println("Safety: simulation only; no fingerprint template writes.");
}

void loop() {
  pollUsbConsole();

  const char *source = "";
  bool touched = detectTouch(source);
  if (!touched) touched = detectSensorTouch(source);
  if (touched) {
    const bool wasAsleep = wakeDisplay();
    Serial.println("ENROLL/1 EVENT touch_detected");
    Serial.printf("ENROLL/1 DIAG touch source=%s woke=%s irq_count=%lu\n",
                  source, wasAsleep ? "yes" : "no",
                  (unsigned long)touchIrqCount);
    showText("Finger detected", "Dashboard controls");
  }

  // Never sleep while a finger is resting on the sensor (pin LOW).
  if (oledOK && !displaySleeping && !pinWasLow &&
      (millis() - activityAt) >= P5_DISPLAY_SLEEP_MS) {
    sleepDisplay();
  }

  // While asleep, report what the firmware can see every few seconds.
  // Idle expectation: gpio6=HIGH, last_getimage=0x02 (no finger).
  if (displaySleeping && (millis() - lastHeartbeatAt) >= SLEEP_HEARTBEAT_MS) {
    lastHeartbeatAt = millis();
    Serial.printf("ENROLL/1 DIAG sleeping gpio6=%s irq_count=%lu sensor_polls=%lu last_getimage=0x%02X\n",
                  digitalRead(Pins::R503_WAKEUP) == LOW ? "LOW" : "HIGH",
                  (unsigned long)touchIrqCount,
                  (unsigned long)sensorPollCount,
                  lastSensorCode);
  }

  delay(2);
}