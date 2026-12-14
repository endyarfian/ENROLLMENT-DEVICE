#pragma once

#include <Arduino.h>

namespace AtomicProtocol {

class SessionManager {
public:
  bool activateAfterSuccessfulHello(const String &requestLine,
                                    const String &responseLine);
  bool isActive() const;

private:
  bool active = false;
};

} // namespace AtomicProtocol
