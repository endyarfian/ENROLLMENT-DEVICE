#include "r503_led_feedback_service.h"

namespace AtomicProtocol {
namespace {

constexpr uint8_t AURA_LED_GRADUAL_ON = 0x05;
constexpr uint8_t AURA_LED_GRADUAL_OFF = 0x06;
constexpr uint8_t AURA_LED_ALWAYS_OFF = 0x04;

constexpr uint8_t IDLE_LED_SPEED = 255;
constexpr uint8_t FEEDBACK_LED_SPEED = 20;
constexpr uint8_t LED_FLASH_COUNT = 0;

constexpr uint32_t IDLE_FADE_DURATION_MS =
    10UL * static_cast<uint32_t>(IDLE_LED_SPEED);
constexpr uint32_t IDLE_OFF_PAUSE_MS = 500UL;
constexpr uint32_t LED_FLASH_DURATION_MS = 2000UL;

constexpr uint8_t COLOR_RED = FINGERPRINT_LED_RED;
constexpr uint8_t COLOR_BLUE = FINGERPRINT_LED_BLUE;
constexpr uint8_t COLOR_PURPLE = FINGERPRINT_LED_PURPLE;

constexpr uint8_t IDLE_COLOR_SEQUENCE[] = {
    COLOR_PURPLE, COLOR_RED, COLOR_PURPLE, COLOR_BLUE
};
constexpr uint8_t IDLE_SEQUENCE_LENGTH =
    sizeof(IDLE_COLOR_SEQUENCE) / sizeof(IDLE_COLOR_SEQUENCE[0]);

enum class IdlePhase : uint8_t { GRADUAL_ON, GRADUAL_OFF, OFF_PAUSE };

bool initialized = false;
bool sleeping = false;
bool enrollmentMode = false;
bool successHold = false;
bool fingerIsPresent = false;
bool transientFeedbackActive = false;
bool touchLedActive = false;
bool ledCommandKnown = false;
bool ledCommandSucceeded = false;
uint8_t idleSequenceIndex = 0;
IdlePhase idlePhase = IdlePhase::GRADUAL_ON;
uint32_t transientFeedbackUntil = 0;
uint32_t nextIdlePhaseAt = 0;

bool setAura(Adafruit_Fingerprint &finger, uint8_t mode, uint8_t speed,
             uint8_t color, uint8_t count) {
  ledCommandSucceeded =
      finger.LEDcontrol(mode, speed, color, count) == FINGERPRINT_OK;
  ledCommandKnown = true;
  return ledCommandSucceeded;
}

void setTouchBlue(Adafruit_Fingerprint &finger) {
  setAura(finger, FINGERPRINT_LED_ON, 0, COLOR_BLUE, 0);
}

void startIdleColor(Adafruit_Fingerprint &finger, uint32_t now,
                    bool resetSequence) {
  touchLedActive = false;
  if (resetSequence) idleSequenceIndex = 0;
  setAura(finger, AURA_LED_GRADUAL_ON, IDLE_LED_SPEED,
          IDLE_COLOR_SEQUENCE[idleSequenceIndex], 0);
  idlePhase = IdlePhase::GRADUAL_ON;
  nextIdlePhaseAt = now + IDLE_FADE_DURATION_MS;
}

void updateEnrollmentBlue(Adafruit_Fingerprint &finger, uint32_t now) {
  if (static_cast<int32_t>(now - nextIdlePhaseAt) < 0) return;
  switch (idlePhase) {
    case IdlePhase::GRADUAL_ON:
      setAura(finger, AURA_LED_GRADUAL_OFF, IDLE_LED_SPEED, COLOR_BLUE, 0);
      idlePhase = IdlePhase::GRADUAL_OFF;
      nextIdlePhaseAt = now + IDLE_FADE_DURATION_MS;
      break;
    case IdlePhase::GRADUAL_OFF:
      setAura(finger, AURA_LED_ALWAYS_OFF, 0, COLOR_BLUE, 0);
      idlePhase = IdlePhase::OFF_PAUSE;
      nextIdlePhaseAt = now + IDLE_OFF_PAUSE_MS;
      break;
    case IdlePhase::OFF_PAUSE:
      setAura(finger, AURA_LED_GRADUAL_ON, IDLE_LED_SPEED, COLOR_BLUE, 0);
      idlePhase = IdlePhase::GRADUAL_ON;
      nextIdlePhaseAt = now + IDLE_FADE_DURATION_MS;
      break;
  }
}

void updateIdleSequence(Adafruit_Fingerprint &finger, uint32_t now) {
  if (static_cast<int32_t>(now - nextIdlePhaseAt) < 0) return;

  switch (idlePhase) {
    case IdlePhase::GRADUAL_ON:
      setAura(finger, AURA_LED_GRADUAL_OFF, IDLE_LED_SPEED,
              IDLE_COLOR_SEQUENCE[idleSequenceIndex], 0);
      idlePhase = IdlePhase::GRADUAL_OFF;
      nextIdlePhaseAt = now + IDLE_FADE_DURATION_MS;
      break;
    case IdlePhase::GRADUAL_OFF:
      setAura(finger, AURA_LED_ALWAYS_OFF, 0,
              IDLE_COLOR_SEQUENCE[idleSequenceIndex], 0);
      idlePhase = IdlePhase::OFF_PAUSE;
      nextIdlePhaseAt = now + IDLE_OFF_PAUSE_MS;
      break;
    case IdlePhase::OFF_PAUSE:
      idleSequenceIndex =
          (idleSequenceIndex + 1U) % IDLE_SEQUENCE_LENGTH;
      setAura(finger, AURA_LED_GRADUAL_ON, IDLE_LED_SPEED,
              IDLE_COLOR_SEQUENCE[idleSequenceIndex], 0);
      idlePhase = IdlePhase::GRADUAL_ON;
      nextIdlePhaseAt = now + IDLE_FADE_DURATION_MS;
      break;
  }
}

} // namespace

void beginR503LedFeedback(Adafruit_Fingerprint &finger, bool sensorReady) {
  initialized = sensorReady;
  sleeping = false;
  enrollmentMode = false;
  successHold = false;
  fingerIsPresent = false;
  transientFeedbackActive = false;
  touchLedActive = false;
  idleSequenceIndex = 0;
  idlePhase = IdlePhase::GRADUAL_ON;
  transientFeedbackUntil = 0;
  nextIdlePhaseAt = 0;
  ledCommandKnown = false;
  ledCommandSucceeded = false;

  if (!initialized) return;
  startIdleColor(finger, millis(), true);
}

void updateR503LedFeedback(Adafruit_Fingerprint &finger, bool fingerPresent,
                           uint32_t now) {
  if (!initialized || sleeping || successHold) return;
  fingerIsPresent = fingerPresent;

  if (enrollmentMode) {
    if (fingerIsPresent) {
      if (!touchLedActive) {
        setAura(finger, FINGERPRINT_LED_ON, 0, COLOR_PURPLE, 0);
        touchLedActive = true;
      }
    } else if (touchLedActive) {
      touchLedActive = false;
      setAura(finger, AURA_LED_GRADUAL_ON, IDLE_LED_SPEED, COLOR_BLUE, 0);
      idlePhase = IdlePhase::GRADUAL_ON;
      nextIdlePhaseAt = now + IDLE_FADE_DURATION_MS;
    } else {
      updateEnrollmentBlue(finger, now);
    }
    return;
  }

  if (transientFeedbackActive) {
    if (static_cast<int32_t>(now - transientFeedbackUntil) < 0) return;
    transientFeedbackActive = false;
    if (fingerIsPresent) {
      setTouchBlue(finger);
      touchLedActive = true;
    } else {
      startIdleColor(finger, now, true);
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
    startIdleColor(finger, now, true);
    return;
  }
  updateIdleSequence(finger, now);
}

void setR503EnrollmentMode(Adafruit_Fingerprint &finger, bool active) {
  if (!initialized) return;
  enrollmentMode = active;
  successHold = false;
  transientFeedbackActive = false;
  touchLedActive = false;
  if (active) {
    sleeping = false;
    setAura(finger, AURA_LED_GRADUAL_ON, IDLE_LED_SPEED, COLOR_BLUE, 0);
    idlePhase = IdlePhase::GRADUAL_ON;
    nextIdlePhaseAt = millis() + IDLE_FADE_DURATION_MS;
  } else {
    startIdleColor(finger, millis(), true);
  }
}

void sleepR503LedFeedback(Adafruit_Fingerprint &finger) {
  if (!initialized) return;
  sleeping = true;
  enrollmentMode = false;
  successHold = false;
  transientFeedbackActive = false;
  touchLedActive = false;
  setAura(finger, AURA_LED_ALWAYS_OFF, 0, COLOR_BLUE, 0);
}

void wakeR503LedFeedback(Adafruit_Fingerprint &finger) {
  if (!initialized) return;
  sleeping = false;
  enrollmentMode = false;
  successHold = false;
  transientFeedbackActive = false;
  touchLedActive = false;
  startIdleColor(finger, millis(), true);
}

void showR503LedFailure(Adafruit_Fingerprint &finger, uint32_t now) {
  if (!initialized) return;
  enrollmentMode = false;
  successHold = false;
  setAura(finger, FINGERPRINT_LED_FLASHING, FEEDBACK_LED_SPEED, COLOR_RED,
          LED_FLASH_COUNT);
  touchLedActive = false;
  transientFeedbackActive = true;
  transientFeedbackUntil = now + 3000UL;
}

void showR503LedResult(Adafruit_Fingerprint &finger, bool success,
                       bool cancelled, uint32_t now) {
  if (!initialized) return;
  enrollmentMode = false;
  successHold = success && !cancelled;
  const uint8_t color = (success && !cancelled) ? COLOR_BLUE : COLOR_RED;
  // The logical feedback lock is independent of LED command success.
  setAura(finger, FINGERPRINT_LED_FLASHING, FEEDBACK_LED_SPEED, color,
          LED_FLASH_COUNT);
  touchLedActive = false;
  transientFeedbackActive = true;
  transientFeedbackUntil = now + LED_FLASH_DURATION_MS;
}

const char *getR503LedCommandStatus() {
  if (!ledCommandKnown) return "unknown";
  return ledCommandSucceeded ? "ok" : "error";
}

} // namespace AtomicProtocol

bool AtomicProtocol::isR503LedFeedbackActive(uint32_t now) {
  return successHold || (transientFeedbackActive &&
         static_cast<int32_t>(now - transientFeedbackUntil) < 0);
}
