# P3 — Fingerprint verification/search

**Firmware:** `src/tests/P3/main.cpp` · **Build:** `pio run -e p3`

1. Ensure a known test template exists from P2 (or another authorized test enrollment).
2. Send `VERIFY` and present the enrolled finger.
3. Repeat 5 times, lifting fully between attempts.
4. Test a finger that is not enrolled; expect `NO_MATCH`, not a sensor fault.
5. Confirm reported slot is the expected test slot and count remains unchanged.

**PASS:** enrolled finger consistently matches the expected slot; unregistered finger returns NOT_FOUND; no template count change.

P3 does not enroll or modify templates.
