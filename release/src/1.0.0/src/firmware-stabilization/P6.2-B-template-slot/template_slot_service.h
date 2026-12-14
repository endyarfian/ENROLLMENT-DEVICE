#pragma once

#include <Arduino.h>
#include <Adafruit_Fingerprint.h>
#include "../protocol_types.h"

namespace AtomicProtocol {

void refreshTemplateSlotForRequest(const String &line,
                                   Adafruit_Fingerprint &finger,
                                   DeviceStatus &status);

} // namespace AtomicProtocol
