#include "template_count_service.h"

#include <ArduinoJson.h>

namespace AtomicProtocol {

void refreshTemplateCountForRequest(const String &line,
                                    Adafruit_Fingerprint &finger,
                                    DeviceStatus &status) {
  JsonDocument request;
  if (deserializeJson(request, line) != DeserializationError::Ok) return;
  if (request["type"] != "command" ||
      request["command"] != "GET_TEMPLATE_COUNT") {
    return;
  }

  if (!status.sensorReady) {
    status.templateCountKnown = false;
    return;
  }

  const uint8_t result = finger.getTemplateCount();
  status.templateCountKnown = (result == FINGERPRINT_OK);
  if (status.templateCountKnown) {
    status.templateCount = finger.templateCount;
  }
}

} // namespace AtomicProtocol
