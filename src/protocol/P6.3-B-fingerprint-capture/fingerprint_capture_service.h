#pragma once

#include <Arduino.h>
#include <Adafruit_Fingerprint.h>
#include "../protocol_types.h"

namespace AtomicProtocol {

// Captures and converts two fingerprint images into the R503's volatile
// character buffers only. This module never creates or stores a model.
bool handleFingerprintCapture(const String &line, String &responseLine,
                              Adafruit_Fingerprint &finger,
                              const DeviceStatus &status,
                              bool protocolSessionActive);
void observeFingerprintPresence(bool known, bool present);
void resetFingerprintCapture();
bool isFingerprintCaptureComplete();

} // namespace AtomicProtocol
