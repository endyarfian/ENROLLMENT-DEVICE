#pragma once

#include <Arduino.h>

namespace AtomicProtocol {

constexpr char PROTOCOL_VERSION[] = "1.0";
constexpr size_t MAX_LINE_LENGTH = 1024;
constexpr size_t MAX_COMMAND_ID_LENGTH = 64;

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
