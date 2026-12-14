#pragma once

#include <Arduino.h>
#include "../protocol_types.h"

namespace AtomicProtocol {

class DeviceEventManager {
public:
  void serviceHandshakeEvents(const DeviceStatus &status);
  void updateFingerPresence(bool present, bool stateKnown,
                            bool sessionActive, bool eventsEnabled = true);
  void serviceFingerEvents(bool sessionActive);
  void resetSessionEvents();

private:
  bool readyEventSent = false;
  bool warningEventSent = false;
  bool previousFingerStateKnown = false;
  bool previousFingerPresent = false;
  bool fingerEventPending = false;
  bool pendingFingerPresent = false;

  void emitEvent(const char *eventName, bool includeFingerState = false,
                 bool fingerPresent = false);
};

} // namespace AtomicProtocol
