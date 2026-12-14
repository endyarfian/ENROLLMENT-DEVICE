#include "session_manager.h"

#include <ArduinoJson.h>
#include <cstring>
#include "../protocol_types.h"

namespace AtomicProtocol {

bool SessionManager::activateAfterSuccessfulHello(
    const String &requestLine, const String &responseLine) {
  JsonDocument request;
  JsonDocument response;

  if (deserializeJson(request, requestLine) != DeserializationError::Ok ||
      deserializeJson(response, responseLine) != DeserializationError::Ok) {
    return false;
  }

  if (request["type"] != "command" ||
      request["protocol"] != PROTOCOL_VERSION ||
      request["command"] != "HELLO" ||
      !request["id"].is<const char *>()) {
    return false;
  }

  if (response["type"] != "response" ||
      response["protocol"] != PROTOCOL_VERSION ||
      response["status"] != "ok" ||
      !response["id"].is<const char *>()) {
    return false;
  }

  const char *requestId = request["id"].as<const char *>();
  const char *responseId = response["id"].as<const char *>();
  if (requestId == nullptr || responseId == nullptr ||
      strcmp(requestId, responseId) != 0) {
    return false;
  }

  active = true;
  return true;
}

bool SessionManager::isActive() const {
  return active;
}

void SessionManager::deactivate() {
  active = false;
}

} // namespace AtomicProtocol
