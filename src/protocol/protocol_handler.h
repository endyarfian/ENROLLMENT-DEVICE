#pragma once

#include <Arduino.h>

namespace AtomicProtocol {

constexpr char PROTOCOL_VERSION[] = "1.0";
constexpr size_t MAX_LINE_LENGTH = 1024;
constexpr size_t MAX_COMMAND_ID_LENGTH = 64;

// Parse one complete JSON line and create exactly one JSON response line.
// P6.1-A intentionally supports only PING; device/enrollment commands are
// added in later protocol stages.
bool handleLine(const String &line, String &responseLine);

} // namespace AtomicProtocol
