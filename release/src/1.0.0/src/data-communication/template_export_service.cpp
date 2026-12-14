#include "template_export_service.h"
#include <ArduinoJson.h>
#include <cstring>

namespace AtomicProtocol {
namespace {
constexpr uint16_t TEMPLATE_PAYLOAD_SIZE = 1536;
constexpr uint16_t USB_CHUNK_SIZE = 384;
constexpr uint8_t USB_CHUNK_COUNT = TEMPLATE_PAYLOAD_SIZE / USB_CHUNK_SIZE;
constexpr uint32_t EXPORT_CACHE_TIMEOUT_MS = 60000;
constexpr uint16_t MAX_SENSOR_PACKET_DATA_SIZE = 256;
constexpr uint8_t MAX_TEMPLATE_PACKETS = 52;
constexpr uint32_t SENSOR_PACKET_TIMEOUT_MS = 5000;
constexpr uint8_t MAX_HEADER_NOISE_BYTES = 64;
constexpr char BASE64_TABLE[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

struct PacketDiagnostics {
  uint8_t type = 0;
  uint16_t length = 0;
  uint16_t bytesRead = 0;
  uint16_t bytesScanned = 0;
  uint16_t checksumReceived = 0;
  uint16_t checksumCalculated = 0;
};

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

void makeError(const char *id, const char *code, String &out,
               int sensorCode = -1) {
  JsonDocument data;
  data["code"] = code;
  if (sensorCode >= 0) data["sensor_code"] = sensorCode;
  makeResponse(id, "error", data, out);
}

void makeTransferError(const char *id, const char *reason,
                       uint8_t packetIndex, uint16_t expectedPacketDataSize,
                       const PacketDiagnostics &diag, String &out) {
  JsonDocument data;
  data["code"] = "TEMPLATE_TRANSFER_INVALID";
  data["failure_stage"] = reason;
  data["expected_packet_data_size"] = expectedPacketDataSize;
  data["packet_index"] = packetIndex;
  data["packet_type"] = diag.type;
  data["packet_length"] = diag.length;
  data["header_bytes_scanned"] = diag.bytesScanned;
  data["body_bytes_received"] = diag.bytesRead;
  if (diag.checksumReceived || diag.checksumCalculated) {
    data["checksum_received"] = diag.checksumReceived;
    data["checksum_calculated"] = diag.checksumCalculated;
  }
  makeResponse(id, "error", data, out);
}

bool readExact(HardwareSerial &serial, uint8_t *buffer, size_t length,
               uint32_t timeoutMs, uint16_t &received) {
  const uint32_t started = millis();
  received = 0;
  while (received < length) {
    while (serial.available() > 0 && received < length) {
      const int value = serial.read();
      if (value < 0) break;
      buffer[received++] = static_cast<uint8_t>(value);
    }
    if (received == length) return true;
    if (millis() - started >= timeoutMs) return false;
    delay(1);
  }
  return true;
}

// Find the EF01 start marker without logging or exposing biometric payload.
// The remaining seven header bytes are then read as one bounded operation.
bool readPacketHeader(HardwareSerial &serial, uint8_t header[9],
                      PacketDiagnostics &diag) {
  uint8_t previous = 0;
  bool found = false;
  const uint32_t started = millis();
  while (millis() - started < SENSOR_PACKET_TIMEOUT_MS &&
         diag.bytesScanned < MAX_HEADER_NOISE_BYTES) {
    if (serial.available() <= 0) {
      delay(1);
      continue;
    }
    const int value = serial.read();
    if (value < 0) continue;
    ++diag.bytesScanned;
    const uint8_t current = static_cast<uint8_t>(value);
    if (previous == 0xEF && current == 0x01) {
      header[0] = 0xEF;
      header[1] = 0x01;
      found = true;
      break;
    }
    previous = current;
  }
  if (!found) return false;
  uint16_t received = 0;
  if (!readExact(serial, header + 2, 7, SENSOR_PACKET_TIMEOUT_MS, received)) {
    diag.bytesRead = received;
    return false;
  }
  diag.type = header[6];
  diag.length = (static_cast<uint16_t>(header[7]) << 8) | header[8];
  return true;
}

uint8_t cachedTemplate[TEMPLATE_PAYLOAD_SIZE] = {};
bool cachedTemplateValid = false;
uint32_t cachedTransferId = 0;
uint32_t cachedTemplateCrc = 0;
uint32_t cachedTemplateAt = 0;
uint32_t transferCounter = 0;

void clearExportCache() {
  memset(cachedTemplate, 0, sizeof(cachedTemplate));
  cachedTemplateValid = false;
  cachedTransferId = 0;
  cachedTemplateCrc = 0;
  cachedTemplateAt = 0;
}

uint32_t nextTransferId() {
  ++transferCounter;
  uint32_t value = (millis() << 8) ^ (transferCounter * 2654435761UL);
  return value == 0 ? ++transferCounter : value;
}

const char *readTemplatePacket(HardwareSerial &serial,
                               uint16_t expectedPayloadSize,
                               uint8_t address[4], bool &addressKnown,
                               uint8_t *destination, uint16_t remaining,
                               uint16_t &payloadReceived,
                               PacketDiagnostics &diag) {
  uint8_t header[9] = {};
  uint8_t body[MAX_SENSOR_PACKET_DATA_SIZE + 2] = {};
  if (!readPacketHeader(serial, header, diag)) return "HEADER_TIMEOUT";

  // R503 marks every non-final chunk as DATA (0x02) and the final
  // chunk as END_DATA (0x08). Do not infer the final packet from a
  // calculated packet count: some modules may emit an additional
  // zero-length END_DATA packet after all template bytes.
  if (diag.type != FINGERPRINT_DATAPACKET &&
      diag.type != FINGERPRINT_ENDDATAPACKET) return "PACKET_TYPE";
  if (diag.length < 2) return "PACKET_LENGTH";

  const uint16_t payloadLength = diag.length - 2;
  if (payloadLength > expectedPayloadSize) return "PACKET_LENGTH";
  if (diag.type == FINGERPRINT_DATAPACKET &&
      payloadLength != expectedPayloadSize) return "PACKET_LENGTH";
  if (payloadLength > remaining) return "TEMPLATE_LENGTH";
  if (!addressKnown) {
    memcpy(address, header + 2, 4);
    addressKnown = true;
  } else if (memcmp(address, header + 2, 4) != 0) {
    return "ADDRESS_MISMATCH";
  }

  if (!readExact(serial, body, diag.length, SENSOR_PACKET_TIMEOUT_MS,
                 diag.bytesRead)) return "BODY_TIMEOUT";

  uint16_t calculated = static_cast<uint16_t>(header[7]) +
                        static_cast<uint16_t>(header[8]) +
                        static_cast<uint16_t>(header[6]);
  for (uint16_t i = 0; i < payloadLength; ++i)
    calculated = static_cast<uint16_t>(calculated + body[i]);

  diag.checksumCalculated = calculated;
  diag.checksumReceived =
      (static_cast<uint16_t>(body[payloadLength]) << 8) |
      body[payloadLength + 1];
  if (calculated != diag.checksumReceived) return "CHECKSUM_MISMATCH";

  memcpy(destination, body, payloadLength);
  payloadReceived = payloadLength;
  return nullptr;
}

const char *receiveTemplate(HardwareSerial &serial, uint8_t *bytes,
                            uint16_t packetPayloadSize,
                            uint8_t &failedPacket,
                            PacketDiagnostics &diag) {
  uint8_t address[4] = {0, 0, 0, 0};
  bool addressKnown = false;
  uint16_t totalReceived = 0;

  for (uint8_t packet = 1; packet <= MAX_TEMPLATE_PACKETS; ++packet) {
    failedPacket = packet;
    uint16_t packetPayload = 0;
    diag = PacketDiagnostics{};

    const char *failure = readTemplatePacket(
        serial, packetPayloadSize, address, addressKnown,
        bytes + totalReceived, TEMPLATE_PAYLOAD_SIZE - totalReceived,
        packetPayload, diag);
    if (failure != nullptr) return failure;

    totalReceived += packetPayload;
    if (diag.type == FINGERPRINT_ENDDATAPACKET) {
      return totalReceived == TEMPLATE_PAYLOAD_SIZE
                 ? nullptr
                 : "TEMPLATE_LENGTH";
    }
  }

  return "PACKET_COUNT";
}

void drainSensorStream(HardwareSerial &serial) {
  const uint32_t started = millis();
  uint32_t lastByteAt = millis();
  while (millis() - started < 300 && millis() - lastByteAt < 40) {
    while (serial.available() > 0) {
      serial.read();
      lastByteAt = millis();
    }
    delay(1);
  }
}

size_t encodeBase64(const uint8_t *input, size_t length, char *output,
                    size_t outputCapacity) {
  const size_t required = 4 * ((length + 2) / 3);
  if (outputCapacity < required + 1) return 0;
  size_t in = 0, out = 0;
  while (in < length) {
    const size_t remaining = length - in;
    const uint32_t a = input[in++];
    const uint32_t b = remaining > 1 ? input[in++] : 0;
    const uint32_t c = remaining > 2 ? input[in++] : 0;
    const uint32_t triple = (a << 16) | (b << 8) | c;
    output[out++] = BASE64_TABLE[(triple >> 18) & 0x3F];
    output[out++] = BASE64_TABLE[(triple >> 12) & 0x3F];
    output[out++] = remaining > 1 ? BASE64_TABLE[(triple >> 6) & 0x3F] : '=';
    output[out++] = remaining > 2 ? BASE64_TABLE[triple & 0x3F] : '=';
  }
  output[out] = '\0';
  return out;
}

uint32_t calculateCrc32(const uint8_t *data, size_t length) {
  uint32_t crc = 0xFFFFFFFFUL;
  for (size_t i = 0; i < length; ++i) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; ++bit)
      crc = (crc >> 1) ^ ((crc & 1U) ? 0xEDB88320UL : 0U);
  }
  return crc ^ 0xFFFFFFFFUL;
}

bool isExportCommand(const JsonDocument &request) {
  if (request["type"] != "command") return false;
  const char *command = request["command"].is<const char *>()
                            ? request["command"].as<const char *>() : "";
  return strcmp(command, "EXPORT_TEMPLATE") == 0 ||
         strcmp(command, "READ_TEMPLATE_CHUNK") == 0 ||
         strcmp(command, "END_TEMPLATE_EXPORT") == 0;
}
} // namespace

void resetTemplateExportCache() { clearExportCache(); }

bool handleTemplateExport(const String &line, String &responseLine,
                          Adafruit_Fingerprint &finger,
                          HardwareSerial &sensorSerial,
                          const DeviceStatus &status,
                          bool protocolSessionActive) {
  JsonDocument request;
  if (deserializeJson(request, line) != DeserializationError::Ok ||
      !request.is<JsonObject>() || !isExportCommand(request))
    return false;

  const char *id = request["id"].is<const char *>()
                       ? request["id"].as<const char *>() : nullptr;
  if (id == nullptr || strlen(id) == 0 ||
      strlen(id) > MAX_COMMAND_ID_LENGTH ||
      request["protocol"] != PROTOCOL_VERSION) {
    makeError(id, "INVALID_MESSAGE", responseLine);
    return true;
  }
  if (!request["data"].is<JsonObject>()) {
    makeError(id, "INVALID_DATA", responseLine);
    return true;
  }
  if (!protocolSessionActive) {
    makeError(id, "SESSION_REQUIRED", responseLine);
    return true;
  }

  const char *command = request["command"].as<const char *>();
  if (strcmp(command, "READ_TEMPLATE_CHUNK") == 0) {
    if (request["data"].size() != 2 ||
        !request["data"]["transfer_id"].is<uint32_t>() ||
        !request["data"]["chunk_index"].is<uint8_t>()) {
      makeError(id, "INVALID_DATA", responseLine);
      return true;
    }
    if (cachedTemplateValid &&
        millis() - cachedTemplateAt > EXPORT_CACHE_TIMEOUT_MS) {
      clearExportCache();
    }
    const uint32_t transferId = request["data"]["transfer_id"].as<uint32_t>();
    const uint8_t chunkIndex = request["data"]["chunk_index"].as<uint8_t>();
    if (!cachedTemplateValid || transferId != cachedTransferId ||
        chunkIndex >= USB_CHUNK_COUNT) {
      makeError(id, "TRANSFER_NOT_AVAILABLE", responseLine);
      return true;
    }
    const uint16_t offset = chunkIndex * USB_CHUNK_SIZE;
    char encoded[4 * ((USB_CHUNK_SIZE + 2) / 3) + 1];
    const size_t encodedLength = encodeBase64(
        cachedTemplate + offset, USB_CHUNK_SIZE, encoded, sizeof(encoded));
    if (encodedLength == 0) {
      makeError(id, "CHUNK_ENCODING_FAILED", responseLine);
      return true;
    }
    JsonDocument data;
    data["transfer_id"] = cachedTransferId;
    data["chunk_index"] = chunkIndex;
    data["offset"] = offset;
    data["chunk_length"] = USB_CHUNK_SIZE;
    data["chunk_base64"] = encoded;
    makeResponse(id, "ok", data, responseLine);
    cachedTemplateAt = millis();
    return true;
  }

  if (strcmp(command, "END_TEMPLATE_EXPORT") == 0) {
    if (request["data"].size() != 1 ||
        !request["data"]["transfer_id"].is<uint32_t>()) {
      makeError(id, "INVALID_DATA", responseLine);
      return true;
    }
    const uint32_t transferId = request["data"]["transfer_id"].as<uint32_t>();
    if (!cachedTemplateValid || transferId != cachedTransferId) {
      makeError(id, "TRANSFER_NOT_AVAILABLE", responseLine);
      return true;
    }
    clearExportCache();
    JsonDocument data;
    data["released"] = true;
    makeResponse(id, "ok", data, responseLine);
    return true;
  }

  if (!status.sensorReady) {
    makeError(id, "SENSOR_UNAVAILABLE", responseLine);
    return true;
  }
  if (request["data"].size() != 1 ||
      !request["data"]["slot"].is<uint16_t>()) {
    makeError(id, "INVALID_DATA", responseLine);
    return true;
  }

  const uint16_t slot = request["data"]["slot"].as<uint16_t>();
  if (slot < 1 || slot > finger.capacity || slot > MAX_PROTOCOL_SLOT) {
    makeError(id, "INVALID_SLOT", responseLine);
    return true;
  }

  // Replace any prior in-memory export before beginning a new one.
  clearExportCache();

  // Read the sensor's current packet configuration before starting the
  // transfer. Adafruit Fingerprint 2.1.4 maps the register enum (0..3) to
  // actual payload sizes (32, 64, 128, 256) in finger.packet_len.
  // getParameters() is read-only; do not call setPacketSize() here.
  while (sensorSerial.available() > 0) sensorSerial.read();
  const uint8_t parametersResult = finger.getParameters();
  if (parametersResult != FINGERPRINT_OK) {
    makeError(id, "SENSOR_PARAMETERS_FAILED", responseLine,
              parametersResult);
    return true;
  }

  const uint16_t packetPayloadSize = finger.packet_len;
  if ((packetPayloadSize != 32 && packetPayloadSize != 64 &&
       packetPayloadSize != 128 && packetPayloadSize != 256) ||
      (TEMPLATE_PAYLOAD_SIZE % packetPayloadSize) != 0) {
    makeError(id, "UNSUPPORTED_PACKET_SIZE", responseLine);
    return true;
  }
  // LOAD + UPLOAD are read-only with respect to the persistent template DB.
  const uint8_t loadResult = finger.loadModel(slot);
  if (loadResult != FINGERPRINT_OK) {
    makeError(id, "TEMPLATE_LOAD_FAILED", responseLine, loadResult);
    return true;
  }
  const uint8_t uploadResult = finger.getModel();
  if (uploadResult != FINGERPRINT_OK) {
    makeError(id, "TEMPLATE_UPLOAD_START_FAILED", responseLine, uploadResult);
    return true;
  }

  uint8_t failedPacket = 0;
  PacketDiagnostics diag;
  const char *failure = receiveTemplate(
      sensorSerial, cachedTemplate, packetPayloadSize, failedPacket, diag);
  if (failure != nullptr) {
    drainSensorStream(sensorSerial);
    clearExportCache();
    makeTransferError(id, failure, failedPacket, packetPayloadSize, diag,
                      responseLine);
    return true;
  }

  cachedTemplateCrc = calculateCrc32(cachedTemplate, sizeof(cachedTemplate));
  cachedTransferId = nextTransferId();
  cachedTemplateAt = millis();
  cachedTemplateValid = true;

  JsonDocument data;
  data["slot"] = slot;
  data["transfer_id"] = cachedTransferId;
  data["template_length"] = TEMPLATE_PAYLOAD_SIZE;
  data["sensor_packet_payload_size"] = packetPayloadSize;
  data["sensor_packet_count"] = failedPacket;
  data["chunk_size"] = USB_CHUNK_SIZE;
  data["chunk_count"] = USB_CHUNK_COUNT;
  data["template_format"] = "r503-template-1536-byte-v1";
  data["encoding"] = "base64-per-chunk";
  data["crc32"] = cachedTemplateCrc;
  data["read_only"] = true;
  makeResponse(id, "ok", data, responseLine);
  if (responseLine.length() > MAX_LINE_LENGTH) {
    clearExportCache();
    makeError(id, "TRANSFER_TOO_LARGE", responseLine);
  }
  return true;
}
} // namespace AtomicProtocol
