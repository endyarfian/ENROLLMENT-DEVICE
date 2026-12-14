#include "protocol_handler.h"

#include <ArduinoJson.h>
#include <cstring>

namespace AtomicProtocol {
namespace {

void buildErrorResponse(const char *id, const char *code, String &out) {
  JsonDocument response;
  response["type"] = "response";
  response["protocol"] = PROTOCOL_VERSION;
  if (id != nullptr) {
    response["id"] = id;
  } else {
    response["id"] = nullptr;
  }
  response["status"] = "error";
  JsonObject data = response["data"].to<JsonObject>();
  data["code"] = code;

  out = "";
  serializeJson(response, out);
}

bool isValidId(const JsonVariantConst &value) {
  if (!value.is<const char *>()) return false;
  const char *id = value.as<const char *>();
  if (id == nullptr) return false;

  const size_t length = strlen(id);
  return length > 0 && length <= MAX_COMMAND_ID_LENGTH;
}

} // namespace

bool handleLine(const String &line, String &responseLine) {
  JsonDocument request;
  const DeserializationError parseError = deserializeJson(request, line);

  if (parseError) {
    buildErrorResponse(nullptr, "INVALID_MESSAGE", responseLine);
    return false;
  }

  // Preserve a valid ID in protocol-error responses where possible.
  const char *id = nullptr;
  if (isValidId(request["id"])) {
    id = request["id"].as<const char *>();
  }

  if (!request.is<JsonObject>()) {
    buildErrorResponse(nullptr, "INVALID_MESSAGE", responseLine);
    return false;
  }

  if (!request["type"].is<const char *>() ||
      strcmp(request["type"].as<const char *>(), "command") != 0) {
    buildErrorResponse(id, "INVALID_MESSAGE", responseLine);
    return false;
  }

  if (!request["protocol"].is<const char *>() ||
      strcmp(request["protocol"].as<const char *>(), PROTOCOL_VERSION) != 0) {
    buildErrorResponse(id, "INVALID_PROTOCOL", responseLine);
    return false;
  }

  if (!isValidId(request["id"])) {
    buildErrorResponse(nullptr, "INVALID_ID", responseLine);
    return false;
  }

  if (!request["command"].is<const char *>() ||
      !request["data"].is<JsonObject>()) {
    buildErrorResponse(id, "INVALID_DATA", responseLine);
    return false;
  }

  const char *command = request["command"].as<const char *>();

  JsonDocument response;
  response["type"] = "response";
  response["protocol"] = PROTOCOL_VERSION;
  response["id"] = id;
  response["status"] = "ok";

  JsonObject data = response["data"].to<JsonObject>();

  if (strcmp(command, "PING") == 0) {
    data["pong"] = true;
  } else {
    response["status"] = "error";
    data["code"] = "UNKNOWN_COMMAND";
  }

  responseLine = "";
  serializeJson(response, responseLine);
  return true;
}

} // namespace AtomicProtocol
