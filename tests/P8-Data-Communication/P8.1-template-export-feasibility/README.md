# P8.1 — R503 Template Export Feasibility

**Status:** Not started. Source/library audit and read-only feasibility investigation.  
**Parent:** [P8 — Data Communication](../README.md)

## Objective

Determine whether the pinned R503 library and current firmware can export an already stored fingerprint template from R503 to ESP32-C3 without modifying persistent sensor data.

## Investigation checklist

- [ ] Confirm the exact Adafruit Fingerprint library version resolved by PlatformIO.
- [ ] Inspect the pinned library implementation and protocol commands for reading/downloading a stored template.
- [ ] Identify the exact API sequence for selecting an occupied slot, loading the template into a sensor character buffer, and transferring bytes to ESP32.
- [ ] Distinguish loading a sensor template from downloading template bytes to the host.
- [ ] Determine actual payload length, packet framing, packet size, checksum behavior, timeout, and error codes from source/protocol evidence.
- [ ] Confirm the method is read-only with respect to sensor flash.
- [ ] Determine whether the library buffers the full template or requires bounded/custom transfer logic.
- [ ] Propose a USB transfer protocol compatible with active-session requirements and JSON Lines.
- [ ] Define host reassembly and SHA-256 verification.
- [ ] Document timeout, partial transfer, malformed chunk, and USB disconnect recovery.

## Safety

- Preserve slots 1 and 2. Latest confirmed state: count=2; slot1 occupied; slot2 occupied; slot3 empty; next available slot=3.
- Do not issue `ENROLL_COMMIT`, `storeModel`, overwrite, delete, `deleteModel()`, or `emptyDatabase()`.
- Do not upload firmware during this feasibility audit.
- Any hardware experiment must be read-only and must not alter persistent template storage.

## Required output

Create `AUDIT-REPORT.md` containing:
1. Exact library version and source/API evidence.
2. Confirmed command sequence and whether it is read-only.
3. Payload length and transfer constraints supported by evidence.
4. Proposed firmware command and chunk framing.
5. Risks, unknowns, and hardware verification steps.
6. Conclusion: feasible, feasible with custom implementation, or blocked.

P8.1 is complete only when source-level findings are clearly separated from hardware-confirmed behavior.
