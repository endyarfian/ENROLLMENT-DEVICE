#include "template_export_service.h"
#include <ArduinoJson.h>
#include <cstring>

namespace AtomicProtocol {
namespace {
constexpr uint16_t TEMPLATE_PAYLOAD_SIZE = 512;
constexpr uint16_t SENSOR_PACKET_DATA_SIZE = 256;
constexpr uint16_t SENSOR_PACKET_LENGTH_FIELD = SENSOR_PACKET_DATA_SIZE + 2;
constexpr uint32_t SENSOR_PACKET_TIMEOUT_MS = 5000;
constexpr char BASE64_TABLE[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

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

bool readExact(HardwareSerial &serial, uint8_t *buffer, size_t length,
               uint32_t timeoutMs) {
  const uint32_t started = millis();
  size_t received = 0;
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

bool readTemplatePacket(HardwareSerial &serial, uint8_t expectedType,
                        uint8_t address[4], uint8_t *destination) {
  uint8_t header[9];
  uint8_t body[SENSOR_PACKET_LENGTH_FIELD];
  if (!readExact(serial, header, sizeof(header), SENSOR_PACKET_TIMEOUT_MS))
    return false;
  if (header[0] != 0xEF || header[1] != 0x01 || header[6] != expectedType)
    return false;

  const uint16_t packetLength =
      (static_cast<uint16_t>(header[7]) << 8) | header[8];
  if (packetLength != SENSOR_PACKET_LENGTH_FIELD) return false;

  if (destination == nullptr) {
    memcpy(address, header + 2, 4);
  } else if (memcmp(address, header + 2, 4) != 0) {
    return false;
  }

  if (!readExact(serial, body, sizeof(body), SENSOR_PACKET_TIMEOUT_MS))
    return false;

  uint16_t calculated = header[7] + header[8] + header[6];
  for (uint16_t i = 0; i < SENSOR_PACKET_DATA_SIZE; ++i)
    calculated = static_cast<uint16_t>(calculated + body[i]);

  const uint16_t received =
      (static_cast<uint16_t>(body[SENSOR_PACKET_DATA_SIZE]) << 8) |
      body[SENSOR_PACKET_DATA_SIZE + 1];
  if (calculated != received) return false;

  if (destination != nullptr)
    memcpy(destination, body, SENSOR_PACKET_DATA_SIZE);
  return true;
}

bool receiveTemplate(HardwareSerial &serial, uint8_t *bytes) {
  uint8_t address[4] = {0, 0, 0, 0};
  if (!readTemplatePacket(serial, FINGERPRINT_DATAPACKET, address, bytes))
    return false;
  if (!readTemplatePacket(serial, FINGERPRINT_ENDDATAPACKET, address,
                          bytes + SENSOR_PACKET_DATA_SIZE))
    return false;
  return true;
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
  return request["type"] == "command" &&
         request["command"] == "EXPORT_TEMPLATE";
}
} // namespace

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
  if (!request["data"].is<JsonObject>() || request["data"].size() != 1 ||
      !request["data"]["slot"].is<uint16_t>()) {
    makeError(id, "INVALID_DATA", responseLine);
    return true;
  }
  if (!protocolSessionActive) {
    makeError(id, "SESSION_REQUIRED", responseLine);
    return true;
  }
  if (!status.sensorReady) {
    makeError(id, "SENSOR_UNAVAILABLE", responseLine);
    return true;
  }

  const uint16_t slot = request["data"]["slot"].as<uint16_t>();
  if (slot < 1 || slot > finger.capacity || slot > MAX_PROTOCOL_SLOT) {
    makeError(id, "INVALID_SLOT", responseLine);
    return true;
  }

  // LOAD copies an existing flash template to character buffer 1.
  // UPLOAD streams that buffer to UART. Neither command writes sensor flash.
  while (sensorSerial.available() > 0) sensorSerial.read();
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

  uint8_t templateBytes[TEMPLATE_PAYLOAD_SIZE];
  if (!receiveTemplate(sensorSerial, templateBytes)) {
    const uint32_t drainStarted = millis();
    uint32_t lastByteAt = millis();
    while (millis() - drainStarted < 250 && millis() - lastByteAt < 40) {
      while (sensorSerial.available() > 0) {
        sensorSerial.read();
        lastByteAt = millis();
      }
      delay(1);
    }
    makeError(id, "TEMPLATE_TRANSFER_INVALID", responseLine);
    return true;
  }

  char encoded[4 * ((TEMPLATE_PAYLOAD_SIZE + 2) / 3) + 1];
  const size_t encodedLength =
      encodeBase64(templateBytes, sizeof(templateBytes), encoded,
                   sizeof(encoded));
  if (encodedLength == 0) {
    makeError(id, "TEMPLATE_ENCODING_FAILED", responseLine);
    return true;
  }

  JsonDocument data;
  data["slot"] = slot;
  data["template_length"] = TEMPLATE_PAYLOAD_SIZE;
  data["template_format"] = "r503-template-512-byte-v1";
  data["encoding"] = "base64";
  data["template_base64"] = encoded;
  data["crc32"] = calculateCrc32(templateBytes, sizeof(templateBytes));
  data["read_only"] = true;
  makeResponse(id, "ok", data, responseLine);
  if (responseLine.length() > MAX_LINE_LENGTH)
    makeError(id, "TRANSFER_TOO_LARGE", responseLine);
  return true;
}
} // namespace AtomicProtocol
