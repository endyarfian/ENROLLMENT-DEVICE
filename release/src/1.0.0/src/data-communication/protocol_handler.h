#pragma once
#include <Arduino.h>
#include "../firmware-stabilization/protocol_types.h"
namespace AtomicProtocol {
bool handleLine(const String &line, String &responseLine,
                const DeviceStatus &deviceStatus);
} // namespace AtomicProtocol
