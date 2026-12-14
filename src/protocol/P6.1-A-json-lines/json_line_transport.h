#pragma once

#include <Arduino.h>

namespace AtomicProtocol {

class JsonLineTransport {
public:
  explicit JsonLineTransport(HardwareSerial &serialPort);
  bool poll(String &line, bool &overlongLine);

private:
  HardwareSerial &serial;
  String rxLine;
  bool discardingOverlongLine;
};

} // namespace AtomicProtocol
