#include "json_line_transport.h"
#include "../protocol_types.h"

namespace AtomicProtocol {

JsonLineTransport::JsonLineTransport(HardwareSerial &serialPort)
    : serial(serialPort), discardingOverlongLine(false) {
  rxLine.reserve(MAX_LINE_LENGTH);
}

bool JsonLineTransport::poll(String &line, bool &overlongLine) {
  overlongLine = false;

  while (serial.available() > 0) {
    const char c = static_cast<char>(serial.read());

    if (c == '\n') {
      if (discardingOverlongLine) {
        discardingOverlongLine = false;
        rxLine = "";
        overlongLine = true;
        return true;
      }

      if (rxLine.endsWith("\r")) {
        rxLine.remove(rxLine.length() - 1);
      }

      line = rxLine;
      rxLine = "";
      return true;
    }

    if (discardingOverlongLine) continue;

    if (rxLine.length() >= MAX_LINE_LENGTH) {
      rxLine = "";
      discardingOverlongLine = true;
      continue;
    }

    rxLine += c;
  }

  return false;
}

} // namespace AtomicProtocol
