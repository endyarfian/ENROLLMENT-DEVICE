#pragma once

#include <Arduino.h>

namespace AtomicProtocol {

class SessionManager {
public:
  bool activateAfterSuccessfulHello(const String &requestLine,
                                    const String &responseLine);
  bool isActive() const;
  void deactivate();

private:
  bool active = false;
};

} // namespace AtomicProtocol
