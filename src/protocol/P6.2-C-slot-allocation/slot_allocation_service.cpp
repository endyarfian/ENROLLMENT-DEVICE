#include "slot_allocation_service.h"

#include <ArduinoJson.h>
#include <cstring>

namespace AtomicProtocol {
namespace {

constexpr uint8_t READ_INDEX_TABLE = 0x1F;
constexpr uint16_t MAX_INDEX_SLOT = 1023;
constexpr uint16_t INDEX_PAGE_SIZE = 256;
constexpr uint8_t INDEX_BYTES_PER_PAGE = 32;
constexpr uint8_t INDEX_ACK_LENGTH = 35;

// Accept only the exact read-only allocation query. No sensor command is sent
// for malformed or unrelated input.
bool isAllocationRequest(const String &line) {
  JsonDocument request;
  if (deserializeJson(request, line) != DeserializationError::Ok) return false;

  if (!request.is<JsonObject>() ||
      request["type"] != "command" ||
      request["protocol"] != PROTOCOL_VERSION ||
      !request["id"].is<const char *>() ||
      request["id"].as<const char *>() == nullptr ||
      strlen(request["id"].as<const char *>()) == 0 ||
      strlen(request["id"].as<const char *>()) > MAX_COMMAND_ID_LENGTH ||
      request["command"] != "GET_NEXT_AVAILABLE_SLOT" ||
      !request["data"].is<JsonObject>() ||
      request["data"].size() != 0) {
    return false;
  }
  return true;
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

bool isOccupied(const uint8_t bitmap[INDEX_BYTES_PER_PAGE],
                uint16_t slotInPage) {
  const uint8_t byteIndex = static_cast<uint8_t>(slotInPage / 8);
  const uint8_t bitIndex = static_cast<uint8_t>(slotInPage % 8);
  return (bitmap[byteIndex] & static_cast<uint8_t>(1U << bitIndex)) != 0;
}

} // namespace

void refreshNextAvailableSlotForRequest(const String &line,
                                        Adafruit_Fingerprint &finger,
                                        DeviceStatus &status) {
  if (!isAllocationRequest(line)) return;

  status.nextAvailableSlotKnown = false;
  status.nextAvailableSlot = 0;
  if (!status.sensorReady) return;

  // Read sensor parameters instead of assuming the R503's advertised capacity.
  if (finger.getParameters() != FINGERPRINT_OK) return;

  // R503 capacity is the number of addressable records. Slot 0 is reserved by
  // this protocol; therefore the highest candidate is capacity - 1.
  const uint16_t capacity = finger.capacity;
  if (capacity <= 1) {
    status.nextAvailableSlotKnown = true;
    return;
  }

  uint16_t maxSlot = capacity - 1;
  if (maxSlot > MAX_INDEX_SLOT) maxSlot = MAX_INDEX_SLOT;

  uint8_t cachedPage = 0xFF;
  uint8_t bitmap[INDEX_BYTES_PER_PAGE] = {};

  for (uint16_t slot = 1; slot <= maxSlot; ++slot) {
    const uint8_t page = static_cast<uint8_t>(slot / INDEX_PAGE_SIZE);
    if (page != cachedPage) {
      if (!readIndexPage(finger, page, bitmap)) return;
      cachedPage = page;
    }

    const uint16_t slotInPage = slot % INDEX_PAGE_SIZE;
    if (!isOccupied(bitmap, slotInPage)) {
      status.nextAvailableSlot = slot;
      status.nextAvailableSlotKnown = true;
      return;
    }
  }

  // A complete successful scan with no free slot is a valid "full" result.
  status.nextAvailableSlot = 0;
  status.nextAvailableSlotKnown = true;
}

} // namespace AtomicProtocol
