#pragma once

#include <Arduino.h>

namespace AtomicProtocol {

constexpr char PROTOCOL_VERSION[] = "1.0";
constexpr size_t MAX_LINE_LENGTH = 1024;
constexpr size_t MAX_COMMAND_ID_LENGTH = 64;
constexpr uint16_t MAX_PROTOCOL_SLOT = 1023;

// R503 reports the highest template index as capacity (manual: IDs 0..N).
// This application reserves index 0, so valid application slots are 1..N.
inline bool isValidTemplateSlot(uint16_t slot, uint16_t capacity) {
  return slot >= 1 && slot <= capacity && slot <= MAX_PROTOCOL_SLOT;
}

struct DeviceStatus {
  bool oledReady;
  bool sensorReady;
  bool displayAwake;
  bool fingerPresent;
  bool fingerStateKnown;
  bool wakeupPinLow;
  bool templateCountKnown;
  uint16_t templateCount;
  bool templateSlotKnown;
  uint16_t templateSlot;
  bool templateSlotOccupied;
  bool nextAvailableSlotKnown;
  uint16_t nextAvailableSlot;
};

} // namespace AtomicProtocol
