#include "template_count_service.h"

#include <ArduinoJson.h>
#include "../protocol_types.h"

namespace AtomicProtocol {

void refreshTemplateCountForRequest(const String &line,
                                    Adafruit_Fingerprint &finger,
                                    DeviceStatus &status) {
  JsonDocument request;
  if (deserializeJson(request, line) != DeserializationError::Ok) return;

  // Do not touch the sensor for malformed or unsupported request envelopes.
  if (!request.is<JsonObject>() ||
      request["type"] != "command" ||
      request["protocol"] != PROTOCOL_VERSION ||
      !request["id"].is<const char *>() ||
      request["command"] != "GET_TEMPLATE_COUNT" ||
      !request["data"].is<JsonObject>()) {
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
