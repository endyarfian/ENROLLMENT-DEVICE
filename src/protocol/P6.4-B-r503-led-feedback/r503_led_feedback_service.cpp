#include "r503_led_feedback_service.h"

namespace AtomicProtocol {
namespace {

constexpr uint8_t LED_SPEED = 40;
constexpr uint8_t LED_FLASH_COUNT = 2;
constexpr uint32_t LED_FLASH_DURATION_MS =
    static_cast<uint32_t>(LED_SPEED) * 10UL * LED_FLASH_COUNT;
constexpr uint32_t IDLE_COLOR_INTERVAL_MS = 5000UL;

constexpr uint8_t COLOR_RED = FINGERPRINT_LED_RED;
constexpr uint8_t COLOR_BLUE = FINGERPRINT_LED_BLUE;

bool initialized = false;
bool fingerIsPresent = false;
bool transientFeedbackActive = false;
bool touchLedActive = false;
uint8_t idleColor = COLOR_BLUE;
uint32_t transientFeedbackUntil = 0;
uint32_t nextIdleColorChangeAt = 0;

bool setAura(Adafruit_Fingerprint &finger, uint8_t mode, uint8_t speed,
             uint8_t color, uint8_t count) {
  return finger.LEDcontrol(mode, speed, color, count) == FINGERPRINT_OK;
}

void setTouchBlue(Adafruit_Fingerprint &finger) {
  setAura(finger, FINGERPRINT_LED_ON, 0, COLOR_BLUE, 0);
}

void setIdleBreathing(Adafruit_Fingerprint &finger, uint32_t now) {
  touchLedActive = false;
  setAura(finger, FINGERPRINT_LED_BREATHING, LED_SPEED, idleColor, 0);
  nextIdleColorChangeAt = now + IDLE_COLOR_INTERVAL_MS;
}

} // namespace

void beginR503LedFeedback(Adafruit_Fingerprint &finger, bool sensorReady) {
  initialized = sensorReady;
  fingerIsPresent = false;
  transientFeedbackActive = false;
  touchLedActive = false;
  idleColor = COLOR_BLUE;
  transientFeedbackUntil = 0;
  nextIdleColorChangeAt = 0;

  if (!initialized) return;
  setIdleBreathing(finger, millis());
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
      setIdleBreathing(finger, now);
    }
    return;
  }

  if (fingerIsPresent) {
    // Send the steady-blue command only on entry, not on every poll cycle.
    if (!touchLedActive) {
      setTouchBlue(finger);
      touchLedActive = true;
    }
    return;
  }

  if (touchLedActive) {
    setIdleBreathing(finger, now);
    return;
  }

  if (static_cast<int32_t>(now - nextIdleColorChangeAt) >= 0) {
    idleColor = (idleColor == COLOR_BLUE) ? COLOR_RED : COLOR_BLUE;
    setIdleBreathing(finger, now);
  }
}

void showR503LedResult(Adafruit_Fingerprint &finger, bool success,
                       bool cancelled, uint32_t now) {
  if (!initialized) return;

  const uint8_t color = (success && !cancelled) ? COLOR_BLUE : COLOR_RED;
  if (!setAura(finger, FINGERPRINT_LED_FLASHING, LED_SPEED, color,
               LED_FLASH_COUNT)) {
    // Keep the current visual state if the LED command itself fails.
    return;
  }

  touchLedActive = false;
  transientFeedbackActive = true;
  transientFeedbackUntil = now + LED_FLASH_DURATION_MS;
}

} // namespace AtomicProtocol
