#include "r503_led_feedback_service.h"

namespace AtomicProtocol {
namespace {

// Standard R503 BI-color Aura LED exposes discrete RED, BLUE, and PURPLE
// selections; it does not accept independent red/blue intensity percentages.
// Therefore the requested percentage curve is quantized to the nearest
// available color. Repeated entries represent separate color steps.
//
// Logical target curve:
// 100/0, 80/20, 60/40, 50/50, 40/60, 20/80, 0/100,
// 20/80, 40/60, 50/50, 60/40, 80/20, then repeat.
//
// BI-color approximation:
// BLUE, BLUE, PURPLE, PURPLE, PURPLE, RED, RED,
// RED, PURPLE, PURPLE, PURPLE, BLUE, then repeat.
constexpr uint8_t IDLE_LED_SPEED = 400;
constexpr uint8_t IDLE_BREATHING_COUNT = 0; // 0 = repeat continuously until the next LED command.
constexpr uint8_t FEEDBACK_LED_SPEED = 40; // Preserve success/failure flash behavior.
constexpr uint8_t LED_FLASH_COUNT = 2;

// Keep each selected color for approximately two 5-second breathing cycles.
// The sensor itself repeats the breathing effect continuously during this time.
constexpr uint32_t IDLE_BREATHING_CYCLE_MS = 5000UL;
constexpr uint32_t IDLE_COLOR_STEP_MS =
    IDLE_BREATHING_CYCLE_MS * 2UL;
constexpr uint32_t LED_FLASH_DURATION_MS = 10000UL;

constexpr uint8_t COLOR_RED = FINGERPRINT_LED_RED;
constexpr uint8_t COLOR_BLUE = FINGERPRINT_LED_BLUE;
constexpr uint8_t COLOR_PURPLE = FINGERPRINT_LED_PURPLE;

constexpr uint8_t IDLE_BICOLOR_SEQUENCE[] = {
    COLOR_BLUE,   // 100% blue / 0% red
    COLOR_BLUE,   // 80% blue / 20% red (nearest: blue)
    COLOR_PURPLE, // 60% blue / 40% red (nearest: purple)
    COLOR_PURPLE, // 50% blue / 50% red
    COLOR_PURPLE, // 40% blue / 60% red (nearest: purple)
    COLOR_RED,    // 20% blue / 80% red (nearest: red)
    COLOR_RED,    // 0% blue / 100% red
    COLOR_RED,    // 20% blue / 80% red
    COLOR_PURPLE, // 40% blue / 60% red
    COLOR_PURPLE, // 50% blue / 50% red
    COLOR_PURPLE, // 60% blue / 40% red
    COLOR_BLUE    // 80% blue / 20% red
};
constexpr uint8_t IDLE_SEQUENCE_LENGTH =
    sizeof(IDLE_BICOLOR_SEQUENCE) / sizeof(IDLE_BICOLOR_SEQUENCE[0]);

bool initialized = false;
bool fingerIsPresent = false;
bool transientFeedbackActive = false;
bool touchLedActive = false;
uint8_t idleSequenceIndex = 0;
uint32_t transientFeedbackUntil = 0;
uint32_t nextIdleColorAt = 0;

bool setAura(Adafruit_Fingerprint &finger, uint8_t mode, uint8_t speed,
             uint8_t color, uint8_t count) {
  return finger.LEDcontrol(mode, speed, color, count) == FINGERPRINT_OK;
}

void setTouchBlue(Adafruit_Fingerprint &finger) {
  setAura(finger, FINGERPRINT_LED_ON, 0, COLOR_BLUE, 0);
}

void setIdleColor(Adafruit_Fingerprint &finger, uint32_t now,
                  bool resetSequence) {
  touchLedActive = false;
  if (resetSequence) idleSequenceIndex = 0;

  setAura(finger, FINGERPRINT_LED_BREATHING, IDLE_LED_SPEED,
          IDLE_BICOLOR_SEQUENCE[idleSequenceIndex], IDLE_BREATHING_COUNT);
  nextIdleColorAt = now + IDLE_COLOR_STEP_MS;
}

void advanceIdleColor(Adafruit_Fingerprint &finger, uint32_t now) {
  idleSequenceIndex = (idleSequenceIndex + 1U) % IDLE_SEQUENCE_LENGTH;
  setAura(finger, FINGERPRINT_LED_BREATHING, IDLE_LED_SPEED,
          IDLE_BICOLOR_SEQUENCE[idleSequenceIndex], IDLE_BREATHING_COUNT);
  nextIdleColorAt = now + IDLE_COLOR_STEP_MS;
}

} // namespace

void beginR503LedFeedback(Adafruit_Fingerprint &finger, bool sensorReady) {
  initialized = sensorReady;
  fingerIsPresent = false;
  transientFeedbackActive = false;
  touchLedActive = false;
  idleSequenceIndex = 0;
  transientFeedbackUntil = 0;
  nextIdleColorAt = 0;

  if (!initialized) return;
  setIdleColor(finger, millis(), true);
}

void updateR503LedFeedback(Adafruit_Fingerprint &finger, bool fingerPresent,
                           uint32_t now) {
  if (!initialized) return;

  fingerIsPresent = fingerPresent;

  if (transientFeedbackActive) {
    if (static_cast<int32_t>(now - transientFeedbackUntil) < 0) return;

    transientFeedbackActive = false;
    if (fingerIsPresent) {
      setTouchBlue(finger);
      touchLedActive = true;
    } else {
      setIdleColor(finger, now, true);
    }
    return;
  }

  if (fingerIsPresent) {
    if (!touchLedActive) {
      setTouchBlue(finger);
      touchLedActive = true;
    }
    return;
  }

  if (touchLedActive) {
    setIdleColor(finger, now, true);
    return;
  }

  if (static_cast<int32_t>(now - nextIdleColorAt) >= 0) {
    advanceIdleColor(finger, now);
  }
}

void showR503LedResult(Adafruit_Fingerprint &finger, bool success,
                       bool cancelled, uint32_t now) {
  if (!initialized) return;

  const uint8_t color = (success && !cancelled) ? COLOR_BLUE : COLOR_RED;
  if (!setAura(finger, FINGERPRINT_LED_FLASHING, FEEDBACK_LED_SPEED, color,
               LED_FLASH_COUNT)) {
    return;
  }

  touchLedActive = false;
  transientFeedbackActive = true;
  transientFeedbackUntil = now + LED_FLASH_DURATION_MS;
}

} // namespace AtomicProtocol
