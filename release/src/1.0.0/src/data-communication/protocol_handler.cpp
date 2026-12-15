#include "protocol_handler.h"

#include <ArduinoJson.h>
#include <cstring>
#include "../firmware-stabilization/P6.4-B-r503-led-feedback/r503_led_feedback_service.h"

namespace AtomicProtocol {
namespace {

constexpr char DEVICE_TYPE[] = "ATOMIC_ENROLLMENT_DEVICE";
constexpr char HARDWARE_TYPE[] = "ESP32-C3";
constexpr char FIRMWARE_VERSION[] = "1.0.0-dev";
constexpr uint16_t MAX_TEMPLATE_SLOT = 1023;

void buildErrorResponse(const char *id, const char *code, String &out) {
  JsonDocument response;
  response["type"] = "response";
  response["protocol"] = PROTOCOL_VERSION;
  response["id"] = id;
  response["status"] = "error";
  response["data"]["code"] = code;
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

void addIdentity(JsonObject data, const DeviceStatus &status) {
  data["device_type"] = DEVICE_TYPE;
  data["device_id"] = nullptr;
  data["firmware_version"] = FIRMWARE_VERSION;
  data["protocol_version"] = PROTOCOL_VERSION;
  data["hardware"] = HARDWARE_TYPE;
  data["state"] = (status.oledReady && status.sensorReady) ? "ready" : "degraded";
}

void addCapabilities(JsonObject data) {
  JsonArray commands = data["commands"].to<JsonArray>();
  commands.add("HELLO");
  commands.add("PING");
  commands.add("GET_INFO");
  commands.add("GET_STATUS");
  commands.add("GET_CAPABILITIES");
  commands.add("GET_TEMPLATE_COUNT");
  commands.add("GET_TEMPLATE_INFO");
  commands.add("GET_NEXT_AVAILABLE_SLOT");
  commands.add("ENROLL_PREPARE");
  commands.add("GET_TEMPORARY_STATE");
  commands.add("ENROLL_CANCEL");
  commands.add("ENROLL_CAPTURE_FIRST");
  commands.add("ENROLL_CAPTURE_SECOND");
  commands.add("ENROLL_COMMIT");
  commands.add("ENROLL_DELETE_TEMPORARY");
  commands.add("ENROLL_UI_STATE");
  commands.add("EXPORT_TEMPLATE");
  commands.add("READ_TEMPLATE_CHUNK");
  commands.add("END_TEMPLATE_EXPORT");

  JsonArray features = data["features"].to<JsonArray>();
  features.add("usb_cdc");
  features.add("json_lines");
  features.add("oled_status");
  features.add("r503_status");
  features.add("r503_led_diagnostics");
  features.add("event_protocol");
  features.add("finger_presence_events");
  features.add("template_count_read");
  features.add("template_slot_status_read");
  features.add("template_slot_allocation_read");
  features.add("enrollment_preparation");
  features.add("fingerprint_image_capture");
  features.add("fingerprint_image_conversion");
  features.add("fingerprint_template_enrollment");
  features.add("temporary_template_cleanup");
  features.add("fingerprint_template_export");
  features.add("chunked_usb_transfer");

  data["fingerprint_template_read"] = true;
  data["fingerprint_template_write"] = true;
  data["fingerprint_template_write_scope"] = "temporary_enrollment_slot_only";
  data["fingerprint_template_delete"] = true;
  data["fingerprint_template_delete_scope"] = "temporary_enrollment_slot_only";
  data["template_slot_status_read"] = true;
  data["template_slot_allocation_read"] = true;
  data["enrollment_preparation"] = true;
  data["fingerprint_image_capture"] = true;
  data["fingerprint_image_conversion"] = true;
  data["fingerprint_template_enrollment"] = true;
}

} // namespace

bool handleLine(const String &line, String &responseLine,
                const DeviceStatus &deviceStatus) {
  JsonDocument request;
  const DeserializationError parseError = deserializeJson(request, line);
  if (parseError) {
    buildErrorResponse(nullptr, "INVALID_MESSAGE", responseLine);
    return false;
  }

  String idStorage;
  const char *id = nullptr;
  if (isValidId(request["id"])) {
    idStorage = request["id"].as<const char *>();
    id = idStorage.c_str();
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
  } else if (strcmp(command, "HELLO") == 0 || strcmp(command, "GET_INFO") == 0) {
    addIdentity(data, deviceStatus);
  } else if (strcmp(command, "GET_STATUS") == 0) {
    data["oled"] = deviceStatus.oledReady ? "ok" : "error";
    data["r503"] = deviceStatus.sensorReady ? "ok" : "error";
    data["r503_led"] = getR503LedCommandStatus();
    data["display"] = deviceStatus.displayAwake ? "awake" : "sleep";
    if (deviceStatus.fingerStateKnown) {
      data["finger_present"] = deviceStatus.fingerPresent;
    } else {
      data["finger_present"] = nullptr;
    }
    data["wakeup_gpio6"] = deviceStatus.wakeupPinLow ? "low" : "high";
  } else if (strcmp(command, "GET_CAPABILITIES") == 0) {
    addCapabilities(data);
  } else if (strcmp(command, "GET_TEMPLATE_COUNT") == 0) {
    if (!deviceStatus.sensorReady) {
      response["status"] = "error";
      data["code"] = "SENSOR_UNAVAILABLE";
    } else if (!deviceStatus.templateCountKnown) {
      response["status"] = "error";
      data["code"] = "SENSOR_READ_FAILED";
    } else {
      data["template_count"] = deviceStatus.templateCount;
    }
  } else if (strcmp(command, "GET_TEMPLATE_INFO") == 0) {
    if (!request["data"]["slot"].is<uint16_t>()) {
      response["status"] = "error";
      data["code"] = "INVALID_DATA";
    } else {
      const uint16_t slot = request["data"]["slot"].as<uint16_t>();
      if (slot < 1 || slot > MAX_TEMPLATE_SLOT) {
        response["status"] = "error";
        data["code"] = "INVALID_DATA";
      } else if (!deviceStatus.sensorReady) {
        response["status"] = "error";
        data["code"] = "SENSOR_UNAVAILABLE";
      } else if (!deviceStatus.templateSlotKnown || deviceStatus.templateSlot != slot) {
        response["status"] = "error";
        data["code"] = "SENSOR_READ_FAILED";
      } else {
        data["slot"] = slot;
        data["occupied"] = deviceStatus.templateSlotOccupied;
      }
    }
  } else if (strcmp(command, "GET_NEXT_AVAILABLE_SLOT") == 0) {
    if (request["data"].size() != 0) {
      response["status"] = "error";
      data["code"] = "INVALID_DATA";
    } else if (!deviceStatus.sensorReady) {
      response["status"] = "error";
      data["code"] = "SENSOR_UNAVAILABLE";
    } else if (!deviceStatus.nextAvailableSlotKnown) {
      response["status"] = "error";
      data["code"] = "SENSOR_READ_FAILED";
    } else if (deviceStatus.nextAvailableSlot == 0) {
      data["available"] = false;
      data["slot"] = nullptr;
    } else {
      data["available"] = true;
      data["slot"] = deviceStatus.nextAvailableSlot;
    }
  } else {
    response["status"] = "error";
    data["code"] = "UNKNOWN_COMMAND";
  }

  responseLine = "";
  serializeJson(response, responseLine);
  return true;
}

} // namespace AtomicProtocol
