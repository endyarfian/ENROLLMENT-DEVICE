#pragma once

#include <Arduino.h>
#include <Adafruit_Fingerprint.h>
#include "../protocol_types.h"

namespace AtomicProtocol {

// Handles ENROLL_PREPARE / ENROLL_CANCEL as an in-RAM preparation session.
// This stage never captures, stores, loads, searches, or deletes templates.
bool handleEnrollmentPreparation(const String &line, String &responseLine,
                                 Adafruit_Fingerprint &finger,
                                 const DeviceStatus &status,
                                 bool protocolSessionActive);
void resetEnrollmentPreparation();
bool restorePreparedEnrollmentSlot(uint16_t slot);
bool getPreparedEnrollmentSlot(uint16_t &slot);

} // namespace AtomicProtocol
