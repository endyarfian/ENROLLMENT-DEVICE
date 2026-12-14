#include "template_slot_service.h"

#include <ArduinoJson.h>
#include <cstring>
#include "../protocol_types.h"

namespace AtomicProtocol {
namespace {

constexpr uint8_t READ_INDEX_TABLE = 0x1F;
constexpr uint16_t INDEX_PAGE_SIZE = 256;
constexpr uint8_t INDEX_BYTES_PER_PAGE = 32;
constexpr uint8_t INDEX_ACK_LENGTH = 35; // status + 32-byte bitmap + checksum

bool parseRequestedSlot(const String &line, uint16_t &slot) {
  JsonDocument request;
  if (deserializeJson(request, line) != DeserializationError::Ok) return false;

  if (!request.is<JsonObject>() ||
      request["type"] != "command" ||
      request["protocol"] != PROTOCOL_VERSION ||
      !request["id"].is<const char *>() ||
      request["id"].as<const char *>() == nullptr ||
      strlen(request["id"].as<const char *>()) == 0 ||
      strlen(request["id"].as<const char *>()) > MAX_COMMAND_ID_LENGTH ||
      request["command"] != "GET_TEMPLATE_INFO" ||
      !request["data"].is<JsonObject>() ||
      !request["data"]["slot"].is<uint16_t>()) {
    return false;
  }

  slot = request["data"]["slot"].as<uint16_t>();
  return slot >= 1 && slot <= MAX_PROTOCOL_SLOT;
}

bool readIndexPage(Adafruit_Fingerprint &finger, uint8_t page,
                   uint8_t bitmap[INDEX_BYTES_PER_PAGE]) {
  uint8_t commandData[] = {READ_INDEX_TABLE, page};
  Adafruit_Fingerprint_Packet command(
      FINGERPRINT_COMMANDPACKET, sizeof(commandData), commandData);
  finger.writeStructuredPacket(command);

  uint8_t emptyData = 0;
  Adafruit_Fingerprint_Packet response(FINGERPRINT_ACKPACKET, 0, &emptyData);
  if (finger.getStructuredPacket(&response) != FINGERPRINT_OK) return false;
  if (response.type != FINGERPRINT_ACKPACKET ||
      response.length != INDEX_ACK_LENGTH ||
      response.data[0] != FINGERPRINT_OK) {
    return false;
  }

  // The library receives the packet but does not validate its checksum.
  // Validate the ACK checksum before trusting the index bitmap.
  uint16_t calculated = response.length + response.type;
  for (uint8_t i = 0; i < 1 + INDEX_BYTES_PER_PAGE; ++i) {
    calculated += response.data[i];
  }
  const uint16_t received =
      (static_cast<uint16_t>(response.data[33]) << 8) | response.data[34];
  if (calculated != received) return false;

  for (uint8_t i = 0; i < INDEX_BYTES_PER_PAGE; ++i) {
    bitmap[i] = response.data[i + 1];
  }
  return true;
}

} // namespace

void refreshTemplateSlotForRequest(const String &line,
                                   Adafruit_Fingerprint &finger,
                                   DeviceStatus &status) {
  uint16_t slot = 0;
  if (!parseRequestedSlot(line, slot)) return;

  status.templateSlotKnown = false;
  status.templateSlot = slot;
  status.templateSlotOccupied = false;

  if (!status.sensorReady) return;
  if (finger.getParameters() != FINGERPRINT_OK ||
      !isValidTemplateSlot(slot, finger.capacity)) return;

  const uint8_t page = static_cast<uint8_t>(slot / INDEX_PAGE_SIZE);
  const uint16_t slotInPage = slot % INDEX_PAGE_SIZE;
  uint8_t bitmap[INDEX_BYTES_PER_PAGE] = {};

  if (!readIndexPage(finger, page, bitmap)) return;

  const uint8_t byteIndex = static_cast<uint8_t>(slotInPage / 8);
  const uint8_t bitIndex = static_cast<uint8_t>(slotInPage % 8);
  status.templateSlotOccupied =
      (bitmap[byteIndex] & static_cast<uint8_t>(1U << bitIndex)) != 0;
  status.templateSlotKnown = true;
}

} // namespace AtomicProtocol
