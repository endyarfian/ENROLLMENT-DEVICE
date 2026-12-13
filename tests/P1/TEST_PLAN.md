# P1 — Read-only fingerprint capture

**Firmware:** `src/tests/P1/main.cpp` · **Build:** `pio run -e p1`

1. Record `TEMPLATE_COUNT` using `COUNT` before testing.
2. Run `CAPTURE`; place a clean, dry finger when prompted.
3. Lift the finger fully, wait briefly, repeat with the **same finger** until there are 3 attempts.
4. Repeat once with a different finger if available.
5. Run `COUNT` again; count must be unchanged.

**PASS:** all intended attempts report `IMAGE_CAPTURE: OK` and `FEATURE_CONVERSION: OK`; no unexplained sensor errors; template count unchanged.

P1 uses only temporary character buffer 1. No model creation, storage, search, deletion, or clear operation.
