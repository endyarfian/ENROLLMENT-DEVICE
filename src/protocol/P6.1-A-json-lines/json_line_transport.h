#pragma once

#include <Arduino.h>

namespace AtomicProtocol {

class JsonLineTransport {
public:
  explicit JsonLineTransport(Stream &serialPort);
  bool poll(String &line, bool &overlongLine);

private:
  Stream &serial;
  String rxLine;
  bool discardingOverlongLine;
};

} // namespace AtomicProtocol
