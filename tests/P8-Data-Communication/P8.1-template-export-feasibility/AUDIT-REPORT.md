# P8.1 — R503 Template Export Feasibility Audit

**Status:** Source-level feasibility confirmed; hardware verification pending. P8.1 is not complete.  
**Audit date:** 14 December 2026  
**Firmware source reviewed:** P7 stabilization entry point and existing P6 template services.  
**Library:** Adafruit Fingerprint Sensor Library 2.1.4, pinned in `platformio.ini`.

## 1. Scope and safety

This is a source/library audit only. No firmware source was changed, no firmware was uploaded, and no persistent sensor operation was performed.

Latest hardware state supplied by the user remains:
- Template count: 2.
- Slot 1 occupied.
- Slot 2 occupied.
- Slot 3 empty.
- Next available slot: 3.

Preserve slots 1 and 2. Do not execute `ENROLL_COMMIT`, `storeModel`, overwrite, delete, `deleteModel()`, or `emptyDatabase()` during export feasibility validation.

## 2. Exact dependency evidence

The repository pins:

```ini
adafruit/Adafruit Fingerprint Sensor Library@2.1.4
```

Source references at the 2.1.4 tag:
- [Adafruit_Fingerprint.cpp](https://github.com/adafruit/Adafruit-Fingerprint-Sensor-Library/blob/2.1.4/Adafruit_Fingerprint.cpp)
- [Adafruit_Fingerprint.h](https://github.com/adafruit/Adafruit-Fingerprint-Sensor-Library/blob/2.1.4/Adafruit_Fingerprint.h)
- [Official show_fingerprint_templates example](https://github.com/adafruit/Adafruit-Fingerprint-Sensor-Library/blob/2.1.4/examples/show_fingerprint_templates/show_fingerprint_templates.ino)

## 3. Source-level findings

### 3.1 API sequence exists

The pinned library declares and implements:
- `loadModel(uint16_t location)`: sends the sensor's LOAD command for the requested slot and asks the sensor to load the model from flash into character buffer 1.
- `getModel()`: sends the UPLOAD command for character buffer 1 and causes the sensor to transfer template data over UART.

The official `show_fingerprint_templates` example calls `loadModel(id)`, checks its result, then calls `getModel()` and reads the subsequent UART data stream.

**Interpretation:** the library provides the required command sequence for exporting a stored template. LOAD/UPLOAD are read operations with respect to the persistent template database; they do not call STORE, DELETE, or EMPTY. This conclusion is based on the pinned library source and must still be confirmed on the actual R503 hardware.

### 3.2 Template payload and packet framing in the official example

The official example documents:
- Two data packets.
- 267 bytes per packet.
- 11 framing/checksum bytes per packet.
- 256 template-data bytes per packet.
- 512 template bytes in total.
- 534 raw UART bytes received for the two packets.

The example copies the first 256-byte payload after the first 9-byte packet header, skips its 2-byte checksum and the next 9-byte header, then copies the second 256-byte payload.

This is strong source/example evidence for a 512-byte template payload in this library's supported sensor protocol path. It is not yet hardware confirmation for the project's particular R503 module/firmware configuration.

### 3.3 Important library limitation

The library's normal `Adafruit_Fingerprint_Packet` structure has a 64-byte data buffer and `getStructuredPacket()` is designed for ordinary bounded command/ACK packets. The official template extractor example therefore reads the template upload stream directly from the sensor UART rather than using `getStructuredPacket()` to collect the complete template.

P8 firmware should not attempt to place the full template upload into the library's 64-byte packet buffer. A dedicated bounded receiver/parser is required.

### 3.4 Official example is not sufficient as production transfer code

The example uses a timed raw-byte collection loop and extracts the payload by fixed offsets. It is useful as evidence of the protocol sequence and expected byte count, but it does not provide the robustness required for P8:
- It does not validate each packet header and checksum before accepting payload bytes.
- It assumes the expected two-packet layout and fixed byte offsets.
- It does not provide a resumable/transactional host transfer protocol.
- It does not define behavior for a partial upload, USB disconnect, or malformed packet.

P8 should implement strict packet validation based on the actual packet format and fail the entire export if any packet is incomplete or invalid. Do not store partial data in PostgreSQL as a completed template.

## 4. Current firmware integration considerations

- P7 entry point is `src/firmware-stabilization/p7_main.cpp`.
- P7 currently services USB commands and polls R503 finger presence in the main loop.
- R503 UART access must be serialized during template export. Pause/guard periodic finger-presence polling and any other sensor commands while the upload stream is being received.
- P7 protocol line length is bounded (protocol transport limit is 1024 bytes). The 512-byte binary payload should be transferred to the host using a deliberately bounded encoding/framing scheme. Do not assume the sensor UART packet framing can be forwarded unchanged as a JSON Lines response.
- Existing active-session gating must remain in force. Template export must not be available before a successful HELLO session.
- The P7 capabilities currently report `fingerprint_template_read = false`; that remains accurate until firmware implementation and verification are complete.

## 5. Proposed P8.2 behavior (not implemented)

A dedicated read-only command is required, with a proposed name such as `EXPORT_TEMPLATE`. Exact schema is pending protocol design.

Minimum behavior:
1. Require an active protocol session.
2. Validate the requested slot range and confirm the slot is occupied.
3. Issue `loadModel(slot)`.
4. Issue `getModel()`.
5. Receive and validate the complete sensor upload packet sequence.
6. Extract exactly the confirmed template payload length.
7. Calculate a checksum over the extracted template bytes.
8. Transfer the bytes to the Front-End in bounded frames/chunks with transfer identity and explicit sequence/length metadata.
9. End with an explicit completion response only after all bytes have been emitted successfully.
10. Abort on timeout, malformed packet, checksum failure, buffer overflow, or session/USB loss. Never report a partial transfer as successful.

The host must reassemble chunks, validate total length and checksum, and only then submit the complete template to the local API.

## 6. Required hardware verification

Before P8.1 can be marked complete:
- [ ] Confirm R503 sensor is ready and current slot state is read-only verified.
- [ ] Select an existing occupied slot for export only; do not alter it.
- [ ] Run the `loadModel(slot)` + `getModel()` sequence using a dedicated read-only diagnostic/test build after explicit upload authorization.
- [ ] Capture the raw UART transfer and confirm packet boundaries, packet lengths, checksums, and total payload length.
- [ ] Confirm exactly 512 template payload bytes are reconstructed (or document the actual hardware result if different).
- [ ] Repeat export and compare SHA-256 values for stability.
- [ ] Re-query template count and slots to prove the persistent database did not change.
- [ ] Record hardware logs and the exact tested firmware/library versions.

No firmware upload or persistent fingerprint operation is authorized by this audit report.

## 7. Conclusion

**Source-level feasibility: FEASIBLE WITH CUSTOM RECEIVER/PARSER.**

The pinned library and official example expose the LOAD → UPLOAD path and demonstrate a 512-byte template extraction split across two 256-byte data packets. The normal library packet receiver is not suitable for the complete template stream because its packet data buffer is only 64 bytes. P8.2 therefore needs a dedicated bounded UART packet receiver and a separate bounded USB transfer protocol.

**Hardware status: NOT YET VERIFIED.** P8.1 remains open until the actual R503 export is captured, parsed, checksum-verified, and shown not to modify the existing sensor template database.
