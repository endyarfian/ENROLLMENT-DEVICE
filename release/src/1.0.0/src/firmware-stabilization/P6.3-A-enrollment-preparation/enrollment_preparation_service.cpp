#include "enrollment_preparation_service.h"

#include <ArduinoJson.h>
#include <cstring>

namespace AtomicProtocol {
namespace {

constexpr uint8_t READ_INDEX_TABLE = 0x1F;
constexpr uint16_t INDEX_PAGE_SIZE = 256;
constexpr uint8_t INDEX_BYTES_PER_PAGE = 32;
constexpr uint8_t INDEX_ACK_LENGTH = 35;

bool prepared = false;
uint16_t preparedSlot = 0;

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

bool readPage(Adafruit_Fingerprint &finger, uint8_t page,
              uint8_t bitmap[INDEX_BYTES_PER_PAGE]) {
  uint8_t commandData[] = {READ_INDEX_TABLE, page};
  Adafruit_Fingerprint_Packet command(
      FINGERPRINT_COMMANDPACKET, sizeof(commandData), commandData);
  finger.writeStructuredPacket(command);

  uint8_t emptyData = 0;
  Adafruit_Fingerprint_Packet response(FINGERPRINT_ACKPACKET, 0, &emptyData);
  if (finger.getStructuredPacket(&response) != FINGERPRINT_OK ||
      response.type != FINGERPRINT_ACKPACKET ||
      response.length != INDEX_ACK_LENGTH ||
      response.data[0] != FINGERPRINT_OK) return false;

  uint16_t sum = response.length + response.type;
  for (uint8_t i = 0; i < 33; ++i) sum += response.data[i];
  const uint16_t received =
      (static_cast<uint16_t>(response.data[33]) << 8) | response.data[34];
  if (sum != received) return false;

  for (uint8_t i = 0; i < INDEX_BYTES_PER_PAGE; ++i)
    bitmap[i] = response.data[i + 1];
  return true;
}

bool findFirstEmptySlot(Adafruit_Fingerprint &finger, uint16_t &slot) {
  if (finger.getParameters() != FINGERPRINT_OK) return false;
  const uint16_t capacity = finger.capacity;
  if (capacity == 0) {
    slot = 0;
    return true;
  }

  uint16_t maxSlot = capacity;
  if (maxSlot > MAX_PROTOCOL_SLOT) maxSlot = MAX_PROTOCOL_SLOT;

  uint8_t cachedPage = 0xFF;
  uint8_t bitmap[INDEX_BYTES_PER_PAGE] = {};
  // Slots 1 and 2 are protected legacy/test templates. Temporary enrollment
  // allocations begin at slot 3 and never select either protected slot.
  for (uint16_t candidate = 3;
       candidate <= maxSlot && isValidTemplateSlot(candidate, capacity);
       ++candidate) {
    const uint8_t page = static_cast<uint8_t>(candidate / INDEX_PAGE_SIZE);
    if (page != cachedPage) {
      if (!readPage(finger, page, bitmap)) return false;
      cachedPage = page;
    }
    const uint16_t inPage = candidate % INDEX_PAGE_SIZE;
    const uint8_t byteIndex = static_cast<uint8_t>(inPage / 8);
    const uint8_t bitIndex = static_cast<uint8_t>(inPage % 8);
    if ((bitmap[byteIndex] & static_cast<uint8_t>(1U << bitIndex)) == 0) {
      slot = candidate;
      return true;
    }
  }
  slot = 0;
  return true;
}

} // namespace

bool handleEnrollmentPreparation(const String &line, String &responseLine,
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
  const bool isPrepare = strcmp(command, "ENROLL_PREPARE") == 0;
  const bool isCancel = strcmp(command, "ENROLL_CANCEL") == 0;
  if (!isPrepare && !isCancel) return false;

  const char *id = request["id"].as<const char *>();
  if (!request["data"].is<JsonObject>() || request["data"].size() != 0) {
    makeError(id, "INVALID_DATA", responseLine);
    return true;
  }
  if (!protocolSessionActive) {
    makeError(id, "SESSION_NOT_READY", responseLine);
    return true;
  }

  // Cancellation only clears volatile RAM state. It must remain available
  // even when the fingerprint sensor is unavailable.
  if (isCancel) {
    const bool wasPrepared = prepared;
    prepared = false;
    preparedSlot = 0;
    JsonDocument data;
    data["cancelled"] = wasPrepared;
    makeResponse(id, "ok", data, responseLine);
    return true;
  }

  if (!status.sensorReady) {
    makeError(id, "SENSOR_UNAVAILABLE", responseLine);
    return true;
  }

  if (prepared) {
    makeError(id, "ENROLLMENT_ALREADY_PREPARED", responseLine);
    return true;
  }

  uint16_t candidate = 0;
  if (!findFirstEmptySlot(finger, candidate)) {
    makeError(id, "SENSOR_READ_FAILED", responseLine);
    return true;
  }
  if (candidate == 0) {
    makeError(id, "NO_AVAILABLE_SLOT", responseLine);
    return true;
  }

  // The slot is only held in volatile RAM. No template write or reservation
  // command is sent to the sensor. Recheck immediately before any future store.
  prepared = true;
  preparedSlot = candidate;
  JsonDocument data;
  data["prepared"] = true;
  data["slot"] = preparedSlot;
  data["persistent"] = false;
  makeResponse(id, "ok", data, responseLine);
  return true;
}

bool restorePreparedEnrollmentSlot(uint16_t slot) {
  if (slot < 3 || slot > MAX_PROTOCOL_SLOT) return false;
  prepared = true;
  preparedSlot = slot;
  return true;
}

void resetEnrollmentPreparation() {
  prepared = false;
  preparedSlot = 0;
}

bool getPreparedEnrollmentSlot(uint16_t &slot) {
  if (!prepared || preparedSlot == 0) return false;
  slot = preparedSlot;
  return true;
}

} // namespace AtomicProtocol
