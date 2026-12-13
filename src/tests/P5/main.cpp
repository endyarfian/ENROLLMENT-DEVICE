#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Fingerprint.h>
#include "pin_config.h"

HardwareSerial FingerSerial(1);
Adafruit_Fingerprint finger(&FingerSerial);
Adafruit_SSD1306 oled(HardwareConfig::OLED_WIDTH, HardwareConfig::OLED_HEIGHT, &Wire, -1);

volatile uint32_t wakeInterruptCount = 0;
uint32_t handledWakeInterruptCount = 0;
bool oledOK = false;
bool ready = false;
bool sleeping = false;
bool wakeSignalLatched = false;
uint32_t wakeHighSince = 0;
uint32_t activityAt = 0;
bool lastWakePinLow = false;
String line;

// P5-only test timeout: 30 seconds. Production baseline remains 10 minutes
// in HardwareConfig::DISPLAY_SLEEP_MS.
constexpr uint32_t P5_DISPLAY_SLEEP_MS = 30UL * 1000UL;

// Require a short stable HIGH interval before accepting another touch.
// This prevents repeated events while the sensor's active-LOW signal is held.
constexpr uint32_t WAKE_RELEASE_STABLE_MS = 30UL;

void IRAM_ATTR wakeISR() {
  // Count every falling edge. The main loop consumes this counter;
  // a stale polling latch must never suppress a real interrupt.
  wakeInterruptCount++;
}

void draw(const char *a, const char *b = "") {
  if (!oledOK || sleeping) return;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.println(a);
  oled.println(b);
  oled.display();
}

void active() {
  activityAt = millis();
  if (sleeping && oledOK) {
    oled.ssd1306_command(SSD1306_DISPLAYON);
    sleeping = false;
    Serial.println("ENROLL/1 EVENT display_wake");
  }
}

void process(String s) {
  s.trim();
  if (!s.startsWith("ENROLL/1 ")) return;

  String c = s.substring(9);
  c.trim();
  String u = c;
  u.toUpperCase();
  active();

  if (u == "PING") {
    Serial.println("ENROLL/1 PONG");
  } else if (u == "INFO") {
    Serial.printf("ENROLL/1 INFO oled=%s r503=%s sleep=%s wakeup=%s\n",
                  oledOK ? "ok" : "error",
                  ready ? "ok" : "error",
                  sleeping ? "yes" : "no",
                  digitalRead(Pins::R503_WAKEUP) == LOW ? "low" : "high");
  } else if (u == "START_ENROLLMENT") {
    draw("Enrollment started", "Follow dashboard");
    Serial.println("ENROLL/1 ACK START_ENROLLMENT");
    Serial.println("ENROLL/1 EVENT prompt=PLACE_FINGER");
  } else if (u == "PROMPT PLACE_FINGER") {
    draw("Tempelkan jari", "");
    Serial.println("ENROLL/1 ACK PROMPT");
  } else if (u == "PROMPT PLACE_AGAIN") {
    draw("Angkat, lalu", "tempelkan lagi");
    Serial.println("ENROLL/1 ACK PROMPT");
  } else if (u == "PROMPT SUCCESS") {
    draw("Enrollment", "berhasil");
    Serial.println("ENROLL/1 ACK PROMPT");
  } else if (u == "PROMPT FAILED") {
    draw("Enrollment gagal", "Coba lagi");
    Serial.println("ENROLL/1 ACK PROMPT");
  } else if (u == "END_ENROLLMENT") {
    draw("Siap", "Menunggu dashboard");
    Serial.println("ENROLL/1 ACK END_ENROLLMENT");
  } else if (u == "COUNT") {
    uint8_t r = finger.getTemplateCount();
    if (r == FINGERPRINT_OK) {
      Serial.printf("ENROLL/1 COUNT value=%u\n", finger.templateCount);
    } else {
      Serial.printf("ENROLL/1 ERROR code=%u\n", r);
    }
  } else {
    Serial.println("ENROLL/1 ERROR unknown_command");
  }
}

void setup() {
  Serial.begin(HardwareConfig::USB_BAUD);

  // Use the proven P3/P4 native USB CDC startup sequence.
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
  ready = finger.verifyPassword();

  pinMode(Pins::R503_WAKEUP, INPUT_PULLUP);
  wakeSignalLatched = (digitalRead(Pins::R503_WAKEUP) == LOW);
  lastWakePinLow = wakeSignalLatched;
  attachInterrupt(digitalPinToInterrupt(Pins::R503_WAKEUP), wakeISR, FALLING);

  draw("P5 System test", "Waiting dashboard");
  activityAt = millis();

  Serial.printf("OLED: %s\n", oledOK ? "OK" : "FAIL");
  Serial.printf("R503: %s\n", ready ? "OK" : "FAIL");
  Serial.printf("R503_WAKEUP: GPIO%u initial=%s\n",
                Pins::R503_WAKEUP,
                wakeSignalLatched ? "LOW" : "HIGH");
  Serial.println("ENROLL/1 READY version=1.0 stage=P5");
  Serial.println("Commands: ENROLL/1 PING | INFO | START_ENROLLMENT | PROMPT PLACE_FINGER | PROMPT PLACE_AGAIN | PROMPT SUCCESS | PROMPT FAILED | END_ENROLLMENT | COUNT");
  Serial.println("Wake: counted FALLING interrupts + active-low polling fallback.");
  Serial.println("Safety: simulation only; no fingerprint template writes.");
}

void loop() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (line.length()) {
        process(line);
        line = "";
      }
    } else if (line.length() < 120) {
      line += c;
    } else {
      line = "";
    }
  }

  // Read the interrupt counter atomically. Every FALLING edge is a
  // wake event, even if the polling latch has not yet been released.
  uint32_t irqCount = 0;
  noInterrupts();
  irqCount = wakeInterruptCount;
  interrupts();

  const uint32_t now = millis();
  const bool wakePinLow = (digitalRead(Pins::R503_WAKEUP) == LOW);
  bool touched = false;

  // Diagnostic: report the physical GPIO6 level whenever it changes.
  // This distinguishes a firmware event-handling problem from a sensor/
  // wiring problem where the R503 WAKEUP output never changes level.
  if (wakePinLow != lastWakePinLow) {
    Serial.printf("ENROLL/1 DIAG wakeup_gpio6=%s irq_count=%lu sleeping=%s\\n",
                  wakePinLow ? "LOW" : "HIGH",
                  (unsigned long)irqCount,
                  sleeping ? "yes" : "no");
    lastWakePinLow = wakePinLow;
  }

  if (irqCount != handledWakeInterruptCount) {
    handledWakeInterruptCount = irqCount;
    touched = true;
    wakeSignalLatched = wakePinLow;
    wakeHighSince = 0;
  }

  // Active-LOW polling is a fallback if a LOW pulse is long enough to be
  // sampled but an interrupt was missed. It does not gate interrupt events.
  if (wakePinLow) {
    wakeHighSince = 0;
    if (!wakeSignalLatched) {
      wakeSignalLatched = true;
      touched = true;
    }
  } else if (wakeSignalLatched) {
    if (wakeHighSince == 0) wakeHighSince = now;
    if (now - wakeHighSince >= WAKE_RELEASE_STABLE_MS) {
      wakeSignalLatched = false;
      wakeHighSince = 0;
    }
  }

  if (touched) {
    active();
    Serial.println("ENROLL/1 EVENT touch_detected");
    draw("Finger detected", "Dashboard controls");
  }

  if (oledOK && !sleeping &&
      millis() - activityAt >= P5_DISPLAY_SLEEP_MS) {
    oled.ssd1306_command(SSD1306_DISPLAYOFF);
    sleeping = true;
    Serial.println("ENROLL/1 EVENT display_sleep");
  }

  delay(2);
}
