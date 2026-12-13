# P2 — Local enrollment into an empty slot

**Firmware:** `src/tests/P2/main.cpp` · **Build:** `pio run -e p2`

⚠️ P2 writes a persistent fingerprint template. Use a test sensor or a slot explicitly confirmed empty. Never choose a slot used by a real operator.

1. Record template count before testing.
2. Read the capacity printed at boot, then pick a test slot within the reported range that is confirmed empty. Send `ENROLL <slot>`.
3. Present the same finger twice, lifting fully between captures.
4. Confirm `P2_RESULT: PASS stored_slot=<slot>`.
5. Run `COUNT`; count should increase by one.
6. Power-cycle the device and verify the count remains.
7. Do not delete the test template during this phase.

**PASS:** two captures combine successfully, one template is stored in the chosen empty slot, and it persists after restart.

If slot status cannot be confirmed as empty, firmware aborts before writing. Actual sensor/library behavior must be verified on hardware.
