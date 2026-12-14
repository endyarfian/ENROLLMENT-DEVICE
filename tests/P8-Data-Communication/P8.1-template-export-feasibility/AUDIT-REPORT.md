# P8.1 — R503 Template Export Feasibility Audit

**Audit status:** PASS for the R503 source feasibility. Subsequent P8.2/P8.3 user-supplied hardware logs (15 December 2026) confirmed successful 1536-byte export, chunk reassembly and CRC32 validation for slots 1 and 2. The historical sections below preserve what was known at the time of the original audit.  
**Audit date:** 15 December 2026  
**Sensor:** GROW R503 / R503-M22 family  
**Library:** Adafruit Fingerprint Sensor Library 2.1.4, pinned in `platformio.ini`.

## 1. Scope and safety

This audit concerns read-only export of existing templates. The firmware uses `loadModel(slot)` followed by `getModel()`; it does not call STORE, DELETE, EMPTY, `storeModel()`, `deleteModel()`, or `emptyDatabase()`.

Latest user-confirmed read-only database state before the latest P8 parser tests:
- Template count: 2.
- Slot 1 occupied.
- Slot 2 occupied.
- Slot 3 empty.
- Next available slot: 3.

Preserve slots 1 and 2. Do not perform persistent enrollment or deletion during export testing.

## 2. Correct R503 payload size

The GROW R503/R503-M22 User Manual, version 1.4, technical specification table explicitly distinguishes:
- **Characteristic value size: 512 bytes**
- **Template size: 1536 bytes**

These are different data structures. The earlier P8 audit incorrectly treated the 512-byte characteristic value as the complete template size. That was an audit error and the 512-byte export contract is superseded.

Manual references:
- [GROW R503/R503-M22 User Manual — technical specifications](https://robu-prod-media.s3.ap-south-1.amazonaws.com/uploads/2024/08/R503-fingerprint-module-user-manual.pdf#page=6)
- [GROW R503/R503-M22 User Manual — UpChar](https://robu-prod-media.s3.ap-south-1.amazonaws.com/uploads/2024/08/R503-fingerprint-module-user-manual.pdf#page=23)
- [GROW R503/R503-M22 User Manual — UART packet sending/receiving process](https://robu-prod-media.s3.ap-south-1.amazonaws.com/uploads/2024/08/R503-fingerprint-module-user-manual.pdf#page=36)

The manual's packet-process section states that packet payload size is configurable to 32, 64, 128, or 256 bytes. For a 128-byte packet size, it describes 1 KiB as eight packets and specifies DATA (0x02) for continuation packets and END_DATA (0x08) for the final packet. The final packet may be shorter than the configured packet size.

## 3. Hardware evidence

The user's R503 reports:
- `expected_packet_data_size: 128`
- `packet_length: 130`
- `packet_type: 0x02` (DATA)

The packet length is payload size plus the two-byte checksum, so 130 means 128 payload bytes plus checksum.

The earlier parser stopped accepting data after 512 bytes. The next hardware run then reported a fifth DATA packet, which is consistent with the manual's 1536-byte template specification and proves that the previous four-packet assumption was too small. It does not yet prove the complete 1536-byte stream or its checksum validity.

## 4. Read-only sensor command sequence

The pinned Adafruit Fingerprint Sensor Library 2.1.4 provides:
- `loadModel(slot)`: load the selected flash-library template into the sensor's character buffer.
- `getModel()`: issue the UPLOAD/UpChar command and receive the data stream from the sensor UART.

The R503 manual identifies UpChar as instruction 0x08 and states that it uploads the template buffer to the upper computer. The instruction does not affect buffer contents. The operation is read-only with respect to the persistent fingerprint library.

The library's normal packet structure is not suitable for receiving a full multi-packet template; P8 uses a dedicated bounded UART parser to validate packet headers, stable module address, packet type, payload length, and checksum.

## 5. Revised P8.2 transfer protocol

The complete 1536-byte template is first received and validated in device RAM. It is then transferred over USB CDC in bounded JSON Lines responses:

1. `EXPORT_TEMPLATE {slot}`
   - Requires an active HELLO session and valid slot.
   - Calls read-only `getParameters()`, `loadModel(slot)`, and `getModel()`.
   - Receives until END_DATA (0x08), bounded to 52 packets.
   - Validates every sensor packet checksum and stable address.
   - Requires exactly 1536 payload bytes.
   - Returns transfer ID, total length, sensor packet size/count, chunk size/count, format, and CRC32. It does not return biometric bytes in this metadata response.

2. `READ_TEMPLATE_CHUNK {transfer_id, chunk_index}`
   - Returns one 384-byte slice encoded as Base64 (512 characters).
   - Four chunks make up the 1536-byte template.
   - The response remains below the 1024-byte JSON Lines bound.

3. `END_TEMPLATE_EXPORT {transfer_id}`
   - Clears the in-memory biometric export cache after host validation.
   - Cache also expires after 60 seconds and is cleared when the USB session is deactivated.

The Host Test Client reassembles the four chunks, validates transfer ID/index/offset/length, verifies total length 1536 and CRC32, and never prints Base64 payload bytes to the serial log. The assembled browser buffer is zeroed after validation.

## 6. Current implementation status

The following source changes have been committed to `main`:
- Firmware receiver now targets 1536 bytes and accepts packet sizes 32/64/128/256.
- Packet reception continues until END_DATA, not a hard-coded fourth packet.
- USB transfer is split into four 384-byte chunks.
- New protocol commands: `READ_TEMPLATE_CHUNK` and `END_TEMPLATE_EXPORT`.
- Host Test Client performs chunk reassembly and CRC32 validation.
- In-memory export cache is cleared after END, on timeout, and when USB session deactivates.
- Raw biometric bytes are not included in diagnostics/logging.

These source changes have **not yet been built or hardware-verified**. A successful compile is the next gate. Upload of the changed image still requires the user's explicit authorization.

## 7. Required hardware verification

- [ ] Build `pio run -e p8` successfully.
- [ ] Obtain explicit authorization before uploading the changed firmware.
- [ ] Verify read-only baseline: count 2, slots 1/2 occupied, slot 3 empty.
- [ ] Export slot 1 only.
- [ ] Confirm R503 transfer reaches END_DATA with exactly 1536 bytes and all packet checksums valid.
- [ ] Confirm Host Test Client receives four chunks, reassembles 1536 bytes, and CRC32 matches.
- [ ] Re-check count and slots; confirm no persistent template changed.
- [ ] Only after slot 1 passes, repeat export for slot 2.
- [ ] Compare repeated exports of a slot using SHA-256 if byte stability is part of the validation run.

## 8. Conclusion

**Protocol/source feasibility:** the GROW manual specifies a 1536-byte template and the UpChar multi-packet protocol; the observed fifth DATA packet is consistent with the earlier 512-byte assumption being incomplete.

**Implementation status:** revised 1536-byte receiver and chunked USB protocol are committed, but compile and hardware validation are pending.

**P8 FULL PASS:** not achieved. Do not treat slot-count queries or a successful build as proof of template export.


## 9. Subsequent hardware validation — 15 December 2026

This section supersedes the historical pending-verification statements in Sections 6–8.

The revised P8.2 firmware successfully exported both existing occupied templates on the user's R503:
- Slot 1: 1536 bytes, 4 × 384-byte chunks, CRC32 \`0xFDF00704\`.
- Slot 2: 1536 bytes, 4 × 384-byte chunks, CRC32 \`0x565EAE98\`.

The P8.3 HTML Host Test Client reassembled both exports and verified CRC32. Both firmware export caches were released successfully. Post-export read-only checks confirmed count 2, slots 1 and 2 occupied, and slot 3 empty. No persistent fingerprint write or delete operation was performed.

The subsequent React application is tracked separately under P8.4; its build and browser/hardware tests are not covered by this audit.
