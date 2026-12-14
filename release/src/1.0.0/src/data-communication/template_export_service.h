#pragma once
#include <Arduino.h>
#include <HardwareSerial.h>
#include <Adafruit_Fingerprint.h>
#include "../firmware-stabilization/protocol_types.h"
namespace AtomicProtocol {
void resetTemplateExportCache();
bool handleTemplateExport(const String &line, String &responseLine,
                          Adafruit_Fingerprint &finger,
                          HardwareSerial &sensorSerial,
                          const DeviceStatus &status,
                          bool protocolSessionActive);
} // namespace AtomicProtocol
