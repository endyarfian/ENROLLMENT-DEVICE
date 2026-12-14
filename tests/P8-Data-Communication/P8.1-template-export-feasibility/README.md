# P8.1 — R503 Template Export Feasibility

**Status:** Source-level feasibility confirmed; hardware verification pending. P8.1 is not complete.  
**Parent:** [P8 — Data Communication](../README.md)

## Objective

Determine whether the pinned R503 library and current firmware can export an already stored fingerprint template from R503 to ESP32-C3 without modifying persistent sensor data.

## Investigation checklist

- [x] Confirm exact Adafruit Fingerprint library version: 2.1.4, pinned in platformio.ini.
- [x] Inspect pinned library API/source: loadModel(slot) followed by getModel().
- [x] Identify source-level sequence: loadModel(slot) loads flash template to character buffer 1; getModel() starts UART upload. Actual R503 hardware confirmation remains pending.
- [ ] Distinguish loading a sensor template from downloading template bytes to the host.
- [x] Source/example evidence: 512 template bytes across two 267-byte packets (256 payload + 9-byte header + 2-byte checksum). Hardware confirmation and robust parser design remain pending.
- [x] Source-level review indicates LOAD/UPLOAD do not write persistent sensor flash; confirm by hardware state checks after export.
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


See [AUDIT-REPORT.md](./AUDIT-REPORT.md) for source evidence, limitations, proposed P8.2 behavior, and outstanding hardware checks. The official example is evidence for the transfer layout, not production-ready parser code.
