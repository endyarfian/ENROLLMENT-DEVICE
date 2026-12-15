#include "template_enrollment_service.h"

#include <ArduinoJson.h>
#include <cstring>
#include <Preferences.h>
#include "../P6.3-A-enrollment-preparation/enrollment_preparation_service.h"
#include "../P6.3-B-fingerprint-capture/fingerprint_capture_service.h"

namespace AtomicProtocol {
namespace {

constexpr uint8_t READ_INDEX_TABLE = 0x1F;
constexpr uint16_t INDEX_PAGE_SIZE = 256;
constexpr uint8_t INDEX_BYTES_PER_PAGE = 32;
constexpr uint8_t INDEX_ACK_LENGTH = 35;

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

bool temporaryTemplateCommitted = false;
uint16_t temporaryTemplateSlot = 0;
uint16_t temporaryTemplateSlots[2] = {0, 0};
uint8_t temporaryTemplateCount = 0;

bool isTemporarySlotTracked(uint16_t slot) {
  for (uint8_t i = 0; i < temporaryTemplateCount; ++i) {
    if (temporaryTemplateSlots[i] == slot) return true;
  }
  return false;
}

void refreshTemporarySlotFlags() {
  temporaryTemplateCommitted = temporaryTemplateCount > 0;
  temporaryTemplateSlot = temporaryTemplateCount > 0
      ? temporaryTemplateSlots[temporaryTemplateCount - 1] : 0;
}

bool persistTemporarySlot(uint16_t slot) {
  if (slot < 3 || isTemporarySlotTracked(slot) || temporaryTemplateCount >= 2) return false;
  Preferences preferences;
  if (!preferences.begin("atom-enroll", false)) return false;
  const char *key = !preferences.isKey("temp_a") ? "temp_a" :
                    (!preferences.isKey("temp_b") ? "temp_b" : nullptr);
  if (key == nullptr) {
    preferences.end();
    return false;
  }
  const size_t written = preferences.putUShort(key, slot);
  preferences.end();
  if (written != sizeof(uint16_t)) return false;
  temporaryTemplateSlots[temporaryTemplateCount++] = slot;
  refreshTemporarySlotFlags();
  return true;
}

bool clearPersistedTemporarySlot(uint16_t slot) {
  Preferences preferences;
  if (!preferences.begin("atom-enroll", false)) return false;
  bool removed = true;
  bool found = false;
  const char *keys[] = {"temp_a", "temp_b", "temp_slot"};
  for (uint8_t keyIndex = 0; keyIndex < 3; ++keyIndex) {
    const char *key = keys[keyIndex];
    if (preferences.isKey(key) && preferences.getUShort(key, 0) == slot) {
      found = true;
      if (!preferences.remove(key)) removed = false;
    }
  }
  preferences.end();
  if (!removed || !found) return false;
  uint8_t writeIndex = 0;
  for (uint8_t i = 0; i < temporaryTemplateCount; ++i) {
    if (temporaryTemplateSlots[i] != slot) {
      temporaryTemplateSlots[writeIndex++] = temporaryTemplateSlots[i];
    }
  }
  while (writeIndex < 2) temporaryTemplateSlots[writeIndex++] = 0;
  temporaryTemplateCount = 0;
  for (uint8_t i = 0; i < 2; ++i) {
    if (temporaryTemplateSlots[i] >= 3) ++temporaryTemplateCount;
  }
  refreshTemporarySlotFlags();
  return true;
}

void restoreTemporaryTemplateRecovery() {
  Preferences preferences;
  if (!preferences.begin("atom-enroll", true)) return;
  temporaryTemplateSlots[0] = preferences.getUShort("temp_a", 0);
  temporaryTemplateSlots[1] = preferences.getUShort("temp_b", 0);
  const uint16_t legacySlot = preferences.getUShort("temp_slot", 0);
  preferences.end();
  if (legacySlot >= 3 && temporaryTemplateSlots[0] != legacySlot &&
      temporaryTemplateSlots[1] != legacySlot) {
    if (temporaryTemplateSlots[0] == 0) temporaryTemplateSlots[0] = legacySlot;
    else if (temporaryTemplateSlots[1] == 0) temporaryTemplateSlots[1] = legacySlot;
  }
  temporaryTemplateCount = 0;
  for (uint8_t i = 0; i < 2; ++i) {
    if (temporaryTemplateSlots[i] >= 3) ++temporaryTemplateCount;
    else temporaryTemplateSlots[i] = 0;
  }
  refreshTemporarySlotFlags();
  // Committed temporary slots are recovery/export targets, not active capture
  // reservations. A fresh ENROLL_PREPARE allocates the next free slot.
}

bool readSlotOccupied(Adafruit_Fingerprint &finger, uint16_t slot,
                      bool &occupied) {
  if (!isValidTemplateSlot(slot, finger.capacity)) return false;
  const uint8_t page = static_cast<uint8_t>(slot / INDEX_PAGE_SIZE);
  const uint16_t slotInPage = slot % INDEX_PAGE_SIZE;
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

  uint16_t calculated = response.length + response.type;
  for (uint8_t i = 0; i < 33; ++i) calculated += response.data[i];
  const uint16_t received =
      (static_cast<uint16_t>(response.data[33]) << 8) | response.data[34];
  if (calculated != received) return false;

  const uint8_t byteIndex = static_cast<uint8_t>(slotInPage / 8);
  const uint8_t bitIndex = static_cast<uint8_t>(slotInPage % 8);
  occupied =
      (response.data[byteIndex + 1] & static_cast<uint8_t>(1U << bitIndex)) != 0;
  return true;
}

} // namespace

bool handleTemplateEnrollment(const String &line, String &responseLine,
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
      request["command"] != "ENROLL_COMMIT") return false;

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

  uint16_t slot = 0;
  if (!getPreparedEnrollmentSlot(slot)) {
    makeError(id, "ENROLLMENT_NOT_PREPARED", responseLine);
    return true;
  }
  if (!isFingerprintCaptureComplete()) {
    makeError(id, "FINGERPRINT_CAPTURE_INCOMPLETE", responseLine);
    return true;
  }
  if (isTemporarySlotTracked(slot)) {
    makeError(id, "TEMPORARY_TEMPLATE_ALREADY_COMMITTED", responseLine);
    return true;
  }

  if (finger.getParameters() != FINGERPRINT_OK) {
    makeError(id, "SENSOR_READ_FAILED", responseLine);
    return true;
  }
  if (!isValidTemplateSlot(slot, finger.capacity)) {
    makeError(id, "INVALID_PREPARED_SLOT", responseLine);
    return true;
  }

  // First occupancy check prevents model creation for a slot that is already used.
  bool occupied = false;
  if (!readSlotOccupied(finger, slot, occupied)) {
    makeError(id, "SENSOR_READ_FAILED", responseLine);
    return true;
  }
  if (occupied) {
    makeError(id, "TARGET_SLOT_OCCUPIED", responseLine);
    return true;
  }

  const uint8_t modelResult = finger.createModel();
  if (modelResult != FINGERPRINT_OK) {
    makeSensorError(id, "FINGERPRINTS_DO_NOT_MATCH", modelResult, responseLine);
    return true;
  }

  // Re-read immediately before the persistent write. Never overwrite a template.
  occupied = false;
  if (!readSlotOccupied(finger, slot, occupied)) {
    makeError(id, "SENSOR_READ_FAILED", responseLine);
    return true;
  }
  if (occupied) {
    makeError(id, "TARGET_SLOT_OCCUPIED", responseLine);
    return true;
  }

  // Persist only the temporary slot marker before writing the sensor model.
  // This is recovery metadata, not biometric data; it survives ESP32 reboot.
  if (!persistTemporarySlot(slot)) {
    makeError(id, "TEMPORARY_SLOT_MARKER_FAILED", responseLine);
    return true;
  }

  const uint8_t storeResult = finger.storeModel(slot);
  if (storeResult != FINGERPRINT_OK) {
    // A sensor error may be ambiguous: keep the recovery marker unless the
    // index table positively confirms that no template was written.
    bool storedDespiteError = true;
    if (readSlotOccupied(finger, slot, occupied) && !occupied) {
      storedDespiteError = false;
    }
    if (storedDespiteError) {
      temporaryTemplateSlot = slot;
      temporaryTemplateCommitted = true;
    } else if (!clearPersistedTemporarySlot(slot)) {
      // Keep the slot recoverable if NVS could not clear its marker.
      temporaryTemplateSlot = slot;
      temporaryTemplateCommitted = true;
    }
    makeSensorError(id, "TEMPLATE_STORE_FAILED", storeResult, responseLine);
    return true;
  }

  JsonDocument data;
  data["stored"] = true;
  data["slot"] = slot;
  data["persistent"] = true;
  data["temporary"] = true;
  temporaryTemplateCommitted = true;
  temporaryTemplateSlot = slot;
  makeResponse(id, "ok", data, responseLine);
  return true;
}

} // namespace AtomicProtocol


namespace AtomicProtocol {

void restoreTemporaryTemplateRecoveryState() {
  restoreTemporaryTemplateRecovery();
}

bool isTemporaryTemplateCleanupPending() {
  return temporaryTemplateCount > 0;
}

bool handleTemporaryTemplateState(const String &line, String &responseLine,
                                  bool protocolSessionActive) {
  JsonDocument request;
  if (deserializeJson(request, line) != DeserializationError::Ok ||
      !request.is<JsonObject>() || request["type"] != "command" ||
      request["protocol"] != PROTOCOL_VERSION ||
      request["command"] != "GET_TEMPORARY_STATE") return false;
  const char *id = request["id"].is<const char *>() ? request["id"].as<const char *>() : nullptr;
  if (id == nullptr || strlen(id) == 0 ||
      strlen(id) > MAX_COMMAND_ID_LENGTH ||
      !request["data"].is<JsonObject>() || request["data"].size() != 0) {
    makeError(id, "INVALID_DATA", responseLine);
    return true;
  }
  if (!protocolSessionActive) {
    makeError(id, "SESSION_NOT_READY", responseLine);
    return true;
  }
  uint16_t preparedSlot = 0;
  const bool prepared = getPreparedEnrollmentSlot(preparedSlot);
  JsonDocument data;
  data["pending"] = temporaryTemplateCommitted;
  data["prepared"] = prepared;
  data["slot"] = prepared ? preparedSlot : 0;
  JsonArray slots = data["slots"].to<JsonArray>();
  for (uint8_t i = 0; i < temporaryTemplateCount; ++i) slots.add(temporaryTemplateSlots[i]);
  makeResponse(id, "ok", data, responseLine);
  return true;
}

bool handleTemporaryTemplateDeletion(const String &line, String &responseLine,
                                     Adafruit_Fingerprint &finger,
                                     const DeviceStatus &status,
                                     bool protocolSessionActive) {
  JsonDocument request;
  if (deserializeJson(request, line) != DeserializationError::Ok ||
      !request.is<JsonObject>() || request["type"] != "command" ||
      request["protocol"] != PROTOCOL_VERSION ||
      request["command"] != "ENROLL_DELETE_TEMPORARY") return false;

  const char *id = request["id"].is<const char *>()
                       ? request["id"].as<const char *>() : nullptr;
  if (id == nullptr || strlen(id) == 0 ||
      strlen(id) > MAX_COMMAND_ID_LENGTH ||
      !request["data"].is<JsonObject>() ||
      request["data"].size() != 1 ||
      !request["data"]["slot"].is<uint16_t>()) {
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
  const uint16_t preparedSlot = request["data"]["slot"].as<uint16_t>();
  if (preparedSlot <= 2 || preparedSlot > MAX_PROTOCOL_SLOT) {
    makeError(id, "TEMPORARY_TEMPLATE_NOT_AUTHORIZED", responseLine);
    return true;
  }

  bool occupied = false;
  if (!readSlotOccupied(finger, preparedSlot, occupied)) {
    makeError(id, "SENSOR_READ_FAILED", responseLine);
    return true;
  }
  if (!isTemporarySlotTracked(preparedSlot)) {
    // Idempotent retry: an untracked slot is accepted only when the sensor
    // index table independently confirms that it is already empty.
    if (!occupied) {
      JsonDocument data;
      data["deleted"] = true;
      data["verified_empty"] = true;
      data["slot"] = preparedSlot;
      data["already_empty"] = true;
      makeResponse(id, "ok", data, responseLine);
    } else {
      makeError(id, "TEMPORARY_TEMPLATE_NOT_AUTHORIZED", responseLine);
    }
    return true;
  }
  if (!occupied) {
    if (!clearPersistedTemporarySlot(preparedSlot)) {
      makeError(id, "TEMPORARY_SLOT_MARKER_CLEAR_FAILED", responseLine);
      return true;
    }
    uint16_t activePreparedSlot = 0;
    if (getPreparedEnrollmentSlot(activePreparedSlot) && activePreparedSlot == preparedSlot) {
      resetEnrollmentPreparation();
    }
    JsonDocument data;
    data["deleted"] = true;
    data["verified_empty"] = true;
    data["slot"] = preparedSlot;
    makeResponse(id, "ok", data, responseLine);
    return true;
  }

  const uint8_t deleteResult = finger.deleteModel(preparedSlot);
  if (deleteResult != FINGERPRINT_OK) {
    makeSensorError(id, "TEMPORARY_TEMPLATE_DELETE_FAILED", deleteResult,
                    responseLine);
    return true;
  }

  occupied = true;
  if (!readSlotOccupied(finger, preparedSlot, occupied) || occupied) {
    makeError(id, "TEMPORARY_TEMPLATE_DELETE_UNVERIFIED", responseLine);
    return true;
  }

  if (!clearPersistedTemporarySlot(preparedSlot)) {
    makeError(id, "TEMPORARY_SLOT_MARKER_CLEAR_FAILED", responseLine);
    return true;
  }
  uint16_t activePreparedSlot = 0;
  if (getPreparedEnrollmentSlot(activePreparedSlot) && activePreparedSlot == preparedSlot) {
    resetEnrollmentPreparation();
  }
  JsonDocument data;
  data["deleted"] = true;
  data["verified_empty"] = true;
  data["slot"] = preparedSlot;
  makeResponse(id, "ok", data, responseLine);
  return true;
}

} // namespace AtomicProtocol
