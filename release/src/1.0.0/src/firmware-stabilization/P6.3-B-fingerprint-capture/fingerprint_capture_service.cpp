#include "fingerprint_capture_service.h"

#include <ArduinoJson.h>
#include "../P6.3-A-enrollment-preparation/enrollment_preparation_service.h"
#include <cstring>

namespace AtomicProtocol {
namespace {

bool firstImageCaptured = false;
bool secondImageCaptured = false;
bool fingerRemovalObserved = false;

void makeResponse(const char *id, const char *status, JsonDocument &data,
                  String &out) {
  JsonDocument response;
  response["type"] = "response";
  response["protocol"] = PROTOCOL_VERSION;
  response["id"] = id;
  response["status"] = status;
  response["data"].set(data.as<JsonVariantConst>());
  out = "";
  serializeJson(response, out);
}

void makeError(const char *id, const char *code, String &out) {
  JsonDocument data;
  data["code"] = code;
  makeResponse(id, "error", data, out);
}

void makeSensorError(const char *id, const char *code, uint8_t sensorCode,
                     String &out) {
  JsonDocument data;
  data["code"] = code;
  data["sensor_code"] = sensorCode;
  makeResponse(id, "error", data, out);
}

} // namespace

bool handleFingerprintCapture(const String &line, String &responseLine,
                              Adafruit_Fingerprint &finger,
                              const DeviceStatus &status,
                              bool protocolSessionActive) {
  JsonDocument request;
  if (deserializeJson(request, line) != DeserializationError::Ok ||
      !request.is<JsonObject>() || request["type"] != "command" ||
      request["protocol"] != PROTOCOL_VERSION ||
      !request["id"].is<const char *>() ||
      request["id"].as<const char *>() == nullptr ||
      strlen(request["id"].as<const char *>()) == 0 ||
      strlen(request["id"].as<const char *>()) > MAX_COMMAND_ID_LENGTH ||
      !request["command"].is<const char *>()) return false;

  const char *command = request["command"].as<const char *>();
  const bool isFirst = strcmp(command, "ENROLL_CAPTURE_FIRST") == 0;
  const bool isSecond = strcmp(command, "ENROLL_CAPTURE_SECOND") == 0;
  if (!isFirst && !isSecond) return false;

  const char *id = request["id"].as<const char *>();
  if (!request["data"].is<JsonObject>() || request["data"].size() != 0) {
    makeError(id, "INVALID_DATA", responseLine);
    return true;
  }
  if (!protocolSessionActive) {
    makeError(id, "SESSION_NOT_READY", responseLine);
    return true;
  }
  if (!status.sensorReady) {
    makeError(id, "SENSOR_UNAVAILABLE", responseLine);
    return true;
  }

  uint16_t preparedSlot = 0;
  if (!getPreparedEnrollmentSlot(preparedSlot)) {
    makeError(id, "ENROLLMENT_NOT_PREPARED", responseLine);
    return true;
  }

  if (isFirst) {
    if (firstImageCaptured) {
      makeError(id, "FIRST_IMAGE_ALREADY_CAPTURED", responseLine);
      return true;
    }
  } else {
    if (!firstImageCaptured) {
      makeError(id, "FIRST_IMAGE_REQUIRED", responseLine);
      return true;
    }
    if (secondImageCaptured) {
      makeError(id, "SECOND_IMAGE_ALREADY_CAPTURED", responseLine);
      return true;
    }
    if (!fingerRemovalObserved) {
      makeError(id, "FINGER_NOT_REMOVED", responseLine);
      return true;
    }
  }

  const uint8_t imageResult = finger.getImage();
  if (imageResult == FINGERPRINT_NOFINGER) {
    makeError(id, "FINGER_NOT_DETECTED", responseLine);
    return true;
  }
  if (imageResult != FINGERPRINT_OK) {
    makeSensorError(id, "IMAGE_CAPTURE_FAILED", imageResult, responseLine);
    return true;
  }

  // A successful image capture consumes the removal transition. If image2Tz
  // fails, another capture attempt must wait for a fresh remove/re-place cycle.
  fingerRemovalObserved = false;

  const uint8_t buffer = isFirst ? 1 : 2;
  const uint8_t conversionResult = finger.image2Tz(buffer);
  if (conversionResult != FINGERPRINT_OK) {
    makeSensorError(id, "IMAGE_CONVERSION_FAILED", conversionResult,
                    responseLine);
    return true;
  }

  if (isFirst) {
    firstImageCaptured = true;
  } else {
    secondImageCaptured = true;
  }

  JsonDocument data;
  data["captured"] = true;
  data["step"] = isFirst ? "first" : "second";
  data["buffer"] = buffer;
  data["prepared_slot"] = preparedSlot;
  data["persistent"] = false;
  makeResponse(id, "ok", data, responseLine);
  return true;
}

void observeFingerprintPresence(bool known, bool present) {
  if (!firstImageCaptured || secondImageCaptured || !known) return;
  if (!present) fingerRemovalObserved = true;
}

bool isFingerprintCaptureComplete() {
  return firstImageCaptured && secondImageCaptured;
}

void resetFingerprintCapture() {
  firstImageCaptured = false;
  secondImageCaptured = false;
  fingerRemovalObserved = false;
}

} // namespace AtomicProtocol
