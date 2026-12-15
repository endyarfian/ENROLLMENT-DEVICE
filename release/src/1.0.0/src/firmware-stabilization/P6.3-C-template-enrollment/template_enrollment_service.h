#pragma once

#include <Arduino.h>
#include <Adafruit_Fingerprint.h>
#include "../protocol_types.h"

namespace AtomicProtocol {

// Creates a model from capture buffers 1 and 2, then stores it only in the
// prepared empty slot after re-reading the sensor index table.
bool handleTemplateEnrollment(const String &line, String &responseLine,
                              Adafruit_Fingerprint &finger,
                              const DeviceStatus &status,
                              bool protocolSessionActive);
void restoreTemporaryTemplateRecoveryState();
bool isTemporaryTemplateCleanupPending();
bool handleTemporaryTemplateState(const String &line, String &responseLine,
                                  bool protocolSessionActive);
bool handleTemporaryTemplateDeletion(const String &line, String &responseLine,
                                     Adafruit_Fingerprint &finger,
                                     const DeviceStatus &status,
                                     bool protocolSessionActive);

} // namespace AtomicProtocol
