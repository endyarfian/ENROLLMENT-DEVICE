# P7.7 — Hardware Regression Test

## Objective
Run controlled regression checks on ESP32-C3 SuperMini, SSD1306 OLED, and R503 after P7 build verification.

## Preconditions
- P6 and P7 builds passed for the previous source revision, but the subsequent hardware run showed that the session still dropped: PING passed once, then GET_INFO/GET_STATUS/GET_CAPABILITIES returned SESSION_REQUIRED.
- The latest source adds a 1,000 ms debounce to the USB Serial/JTAG host-absence check to ignore brief SOF-presence gaps.
- Rerun both P6 and P7 builds after pulling the debounce correction.
- Obtain explicit authorization before uploading this newly corrected P7 firmware image.
- Confirm the target is the ESP32-C3 SuperMini on COM7.
- Record a fresh read-only R503 template count and slot inspection before testing.
- Latest known sensor snapshot from P6.5: count 2; slot 1 occupied; slot 2 occupied; slot 3 empty; next available slot 3. Re-read before testing rather than assuming this snapshot is still current.
- Templates in slots 1 and 2 must remain intact.
- No persistent enrollment, template overwrite, delete, or database-clear operation is part of this regression plan.

## Test sequence

### A. Boot and USB CDC
- [ ] Build P6 and P7 after the 1,000 ms USB absence debounce correction.
- [ ] Upload the newly corrected P7 image only after explicit authorization.
- [ ] Observe boot and OLED startup.
- [ ] Connect Host Test Client to COM7 at 115200 baud.
- [ ] Confirm automatic HELLO and expected device type, hardware, protocol, and ready state.
- [ ] Record whether the ROM boot banner appears before valid JSON; do not treat the banner itself as a protocol response.

### B. Read-only protocol and session persistence
- [ ] Immediately run PING after HELLO; it must return PONG, not SESSION_REQUIRED.
- [ ] Run GET_INFO.
- [ ] Run GET_STATUS.
- [ ] Run GET_CAPABILITIES.
- [ ] Run GET_TEMPLATE_COUNT.
- [ ] Run GET_TEMPLATE_INFO for slots 1, 2, and 3.
- [ ] Run GET_NEXT_AVAILABLE_SLOT.
- [ ] Leave the client idle for at least 60 seconds, then run PING again.
- [ ] Confirm all read-only results are internally consistent.

### C. Sensor and display behavior
- [ ] Confirm R503 readiness is reported.
- [ ] Confirm OLED boot/status display is visible.
- [ ] Touch and remove a finger; confirm FINGER_DETECTED and FINGER_REMOVED events.
- [ ] Observe R503 LED feedback and record any recovery/diagnostic messages.
- [ ] Do not start an enrollment workflow.

### D. USB session lifecycle
- [ ] Physically disconnect USB host while firmware remains powered, if the hardware setup permits this safely.
- [ ] Reconnect COM7 and confirm automatic HELLO.
- [ ] Confirm a new authorized session is established and no stale finger event is replayed.
- [ ] Record separately whether browser Web Serial port close (without physically unplugging USB) leaves the session active. This firmware bus-reset callback does not guarantee detection of a logical browser-port close.

### E. Fingerprint integrity
- [ ] Repeat GET_TEMPLATE_COUNT and GET_TEMPLATE_INFO for slots 1–3.
- [ ] Confirm template count and slots 1 and 2 are unchanged from the pre-test snapshot.
- [ ] Confirm no template write/commit/delete/clear command was issued.

## Evidence to record
- Upload authorization and upload result.
- COM port and baud rate.
- Full serial/host-client log, including boot banner and HELLO.
- Immediate and delayed PING results.
- Read-only template state before and after.
- OLED and R503 readiness observations.
- Physical USB disconnect/reconnect observations.
- Any error/recovery messages and whether recovery succeeded.

## Result
Status: **IN PROGRESS — 1,000 ms USB absence debounce committed; awaiting local P6/P7 builds and explicit authorization for the new P7 upload.**

A successful build does not prove hardware behavior. Do not run persistent enrollment, overwrite, delete, or database-clear commands as part of routine regression.
