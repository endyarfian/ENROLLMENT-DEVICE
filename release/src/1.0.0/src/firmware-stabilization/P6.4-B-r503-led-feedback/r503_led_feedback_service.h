#pragma once

#include <Arduino.h>
#include <Adafruit_Fingerprint.h>

namespace AtomicProtocol {

// R503 Aura LED feedback. Uses the sensor's UART LED command only; it never
// reads, creates, stores, loads, searches, or deletes fingerprint templates.
void beginR503LedFeedback(Adafruit_Fingerprint &finger, bool sensorReady);
void setR503EnrollmentMode(Adafruit_Fingerprint &finger, bool active);
void updateR503LedFeedback(Adafruit_Fingerprint &finger, bool fingerPresent,
                           uint32_t now);
void showR503LedResult(Adafruit_Fingerprint &finger, bool success,
                       bool cancelled, uint32_t now);
void showR503LedFailure(Adafruit_Fingerprint &finger, uint32_t now);

// True while the post-command LED feedback lock is active.
bool isR503LedFeedbackActive(uint32_t now);

// Last LED command diagnostic: "unknown", "ok", or "error".
const char *getR503LedCommandStatus();

} // namespace AtomicProtocol


// Idle power-management hooks; these commands control only the R503 aura LED.
namespace AtomicProtocol {
void sleepR503LedFeedback(Adafruit_Fingerprint &finger);
void wakeR503LedFeedback(Adafruit_Fingerprint &finger);
}
