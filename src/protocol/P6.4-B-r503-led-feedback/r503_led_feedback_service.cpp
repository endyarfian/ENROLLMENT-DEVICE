#include "r503_led_feedback_service.h"

namespace AtomicProtocol {
namespace {

// The standard R503 Aura LED supports discrete red, blue, and purple colors.
// Gradual OFF followed by gradual ON gives a soft fade-through-dark transition;
// it is not a true simultaneous RGB crossfade.
constexpr uint8_t LED_SPEED = 40;
constexpr uint8_t LED_FLASH_COUNT = 2;
constexpr uint32_t LED_MIN_CYCLE_MS = 5000UL;
constexpr uint32_t LED_FLASH_DURATION_MS =
    LED_MIN_CYCLE_MS * LED_FLASH_COUNT;
constexpr uint32_t IDLE_FADE_STEP_MS = LED_MIN_CYCLE_MS;

constexpr uint8_t COLOR_RED = FINGERPRINT_LED_RED;
constexpr uint8_t COLOR_BLUE = FINGERPRINT_LED_BLUE;
constexpr uint8_t COLOR_PURPLE = FINGERPRINT_LED_PURPLE;

enum class IdleFadePhase : uint8_t {
  FadeIn,
  FadeOut
};

// Desired repeating color order: blue -> purple -> red -> purple -> blue.
constexpr uint8_t IDLE_COLORS[] = {
    COLOR_BLUE, COLOR_PURPLE, COLOR_RED, COLOR_PURPLE
};
constexpr uint8_t IDLE_COLOR_COUNT =
    sizeof(IDLE_COLORS) / sizeof(IDLE_COLORS[0]);

bool initialized = false;
bool fingerIsPresent = false;
bool transientFeedbackActive = false;
bool touchLedActive = false;
uint8_t idleColorIndex = 0;
IdleFadePhase idleFadePhase = IdleFadePhase::FadeIn;
uint32_t transientFeedbackUntil = 0;
uint32_t nextIdleFadeAt = 0;

bool setAura(Adafruit_Fingerprint &finger, uint8_t mode, uint8_t speed,
             uint8_t color, uint8_t count) {
  return finger.LEDcontrol(mode, speed, color, count) == FINGERPRINT_OK;
}

void setTouchBlue(Adafruit_Fingerprint &finger) {
  setAura(finger, FINGERPRINT_LED_ON, 0, COLOR_BLUE, 0);
}

void beginIdleFadeIn(Adafruit_Fingerprint &finger, uint32_t now) {
  touchLedActive = false;
  idleFadePhase = IdleFadePhase::FadeIn;
  setAura(finger, FINGERPRINT_LED_GRADUAL_ON, LED_SPEED,
          IDLE_COLORS[idleColorIndex], 0);
  nextIdleFadeAt = now + IDLE_FADE_STEP_MS;
}

void advanceIdleFade(Adafruit_Fingerprint &finger, uint32_t now) {
  if (idleFadePhase == IdleFadePhase::FadeIn) {
    setAura(finger, FINGERPRINT_LED_GRADUAL_OFF, LED_SPEED,
            IDLE_COLORS[idleColorIndex], 0);
    idleFadePhase = IdleFadePhase::FadeOut;
  } else {
    idleColorIndex = (idleColorIndex + 1U) % IDLE_COLOR_COUNT;
    setAura(finger, FINGERPRINT_LED_GRADUAL_ON, LED_SPEED,
            IDLE_COLORS[idleColorIndex], 0);
    idleFadePhase = IdleFadePhase::FadeIn;
  }
  nextIdleFadeAt = now + IDLE_FADE_STEP_MS;
}

} // namespace

void beginR503LedFeedback(Adafruit_Fingerprint &finger, bool sensorReady) {
  initialized = sensorReady;
  fingerIsPresent = false;
  transientFeedbackActive = false;
  touchLedActive = false;
  idleColorIndex = 0;
  idleFadePhase = IdleFadePhase::FadeIn;
  transientFeedbackUntil = 0;
  nextIdleFadeAt = 0;

  if (!initialized) return;
  beginIdleFadeIn(finger, millis());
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
      idleColorIndex = 0;
      beginIdleFadeIn(finger, now);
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
    idleColorIndex = 0;
    beginIdleFadeIn(finger, now);
    return;
  }

  if (static_cast<int32_t>(now - nextIdleFadeAt) >= 0) {
    advanceIdleFade(finger, now);
  }
}

void showR503LedResult(Adafruit_Fingerprint &finger, bool success,
                       bool cancelled, uint32_t now) {
  if (!initialized) return;

  const uint8_t color = (success && !cancelled) ? COLOR_BLUE : COLOR_RED;
  if (!setAura(finger, FINGERPRINT_LED_FLASHING, LED_SPEED, color,
               LED_FLASH_COUNT)) {
    return;
  }

  touchLedActive = false;
  transientFeedbackActive = true;
  // R503 documentation specifies a minimum 5-second cycle. Avoid the old
  // speed*10ms estimate, which could restore idle state before two flashes end.
  transientFeedbackUntil = now + LED_FLASH_DURATION_MS;
}

} // namespace AtomicProtocol
