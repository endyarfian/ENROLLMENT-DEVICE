// P6.1-A - A.T.O.M. Enrollment Protocol framing/parser smoke test
// Transport: USB CDC, UTF-8 JSON Lines, LF delimiter.
// No fingerprint template operations are performed in this stage.

#include <Arduino.h>
#include "protocol_handler.h"

namespace {

String rxLine;
bool discardingOverlongLine = false;

void emitError(const char *code) {
  String line;
  line.reserve(160);
  line = "{\"type\":\"response\",\"protocol\":\"1.0\",\"id\":null,"
         "\"status\":\"error\",\"data\":{\"code\":\"";
  line += code;
  line += "\"}}";
  Serial.println(line);
}

void processReceivedLine() {
  if (rxLine.length() == 0) return;

  String response;
  response.reserve(256);
  AtomicProtocol::handleLine(rxLine, response);
  if (response.length() > 0) {
    Serial.println(response);
  }
  rxLine = "";
}

void pollUsbSerial() {
  while (Serial.available() > 0) {
    const char c = static_cast<char>(Serial.read());

    if (c == '\n') {
      if (discardingOverlongLine) {
        emitError("INVALID_MESSAGE");
        discardingOverlongLine = false;
        rxLine = "";
      } else {
        // Accept CRLF by removing the CR before parsing.
        if (rxLine.endsWith("\r")) rxLine.remove(rxLine.length() - 1);
        processReceivedLine();
      }
      continue;
    }

    if (discardingOverlongLine) continue;

    if (rxLine.length() >= AtomicProtocol::MAX_LINE_LENGTH) {
      rxLine = "";
      discardingOverlongLine = true;
      continue;
    }

    rxLine += c;
  }
}

} // namespace

void setup() {
  Serial.begin(115200);

  const uint32_t startedAt = millis();
  while (!Serial && (millis() - startedAt) < 8000UL) {
    delay(10);
  }

  // No plain-text boot banner: every transmitted line must be valid JSON.
}

void loop() {
  pollUsbSerial();
  delay(2);
}
