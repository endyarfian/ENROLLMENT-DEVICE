#include "device_event_manager.h"

#include <ArduinoJson.h>

namespace AtomicProtocol {

void DeviceEventManager::emitEvent(const char *eventName,
                                   bool includeFingerState,
                                   bool fingerPresent) {
  JsonDocument event;
  event["type"] = "event";
  event["protocol"] = PROTOCOL_VERSION;
  event["event"] = eventName;

  if (includeFingerState) {
    event["data"]["finger_present"] = fingerPresent;
  } else {
    event["data"].to<JsonObject>();
  }

  String line;
  line.reserve(192);
  serializeJson(event, line);
  Serial.println(line);
}

void DeviceEventManager::serviceHandshakeEvents(const DeviceStatus &status) {
  if (!readyEventSent) {
    emitEvent("DEVICE_READY");
    readyEventSent = true;
  }

  if ((!status.oledReady || !status.sensorReady) && !warningEventSent) {
    emitEvent("DEVICE_WARNING");
    warningEventSent = true;
  }
}

void DeviceEventManager::resetSessionEvents() {
  // Discard only session-scoped fingerprint transitions. Preserve the
  // one-time boot readiness/warning event flags.
  fingerEventPending = false;
  pendingFingerPresent = false;
  previousFingerStateKnown = false;
  previousFingerPresent = false;
}

void DeviceEventManager::updateFingerPresence(bool present, bool stateKnown,
                                             bool sessionActive,
                                             bool eventsEnabled) {
  if (!stateKnown) return;

  // During feedback lock, keep the physical baseline synchronized but discard
  // transitions so no touch events are queued for later delivery.
  if (!eventsEnabled) {
    previousFingerPresent = present;
    previousFingerStateKnown = true;
    fingerEventPending = false;
    return;
  }

  if (!previousFingerStateKnown) {
    previousFingerPresent = present;
    previousFingerStateKnown = true;
    return;
  }

  if (present == previousFingerPresent) return;

  previousFingerPresent = present;
  if (sessionActive) {
    pendingFingerPresent = present;
    fingerEventPending = true;
  }
}

void DeviceEventManager::serviceFingerEvents(bool sessionActive) {
  if (!sessionActive || !fingerEventPending) return;

  emitEvent(pendingFingerPresent ? "FINGER_DETECTED" : "FINGER_REMOVED",
            true, pendingFingerPresent);
  fingerEventPending = false;
}

} // namespace AtomicProtocol
