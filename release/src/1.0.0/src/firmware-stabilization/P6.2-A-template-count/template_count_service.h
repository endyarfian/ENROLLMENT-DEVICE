#pragma once

#include <Arduino.h>
#include <Adafruit_Fingerprint.h>
#include "../protocol_types.h"

namespace AtomicProtocol {

void refreshTemplateCountForRequest(const String &line,
                                    Adafruit_Fingerprint &finger,
                                    DeviceStatus &status);

} // namespace AtomicProtocol
