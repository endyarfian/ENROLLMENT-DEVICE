# P8.4 — React Front-End Validation

**Implementation status:** Source scaffold and first functional Web Serial workflow are committed. Local install/build and browser/hardware regression are still pending.

## Scope

Validate the React + Vite + TypeScript application in `apps/enrollment-web/` against the already-tested P8 firmware contract.

P8.4 covers:
- Web Serial connection at 115200 baud.
- Protocol 1.0 HELLO handshake.
- Device identity, template count, next available slot and slot occupancy reads.
- Read-only export of an existing R503 template.
- Four 384-byte Base64 chunks, strict reassembly and 1536-byte length check.
- CRC32 verification against firmware metadata and SHA-256 calculation for later persistence verification.
- Temporary operator name and SIM-valid-until metadata fields.
- In-memory biometric buffer cleanup on clear, disconnect and component unmount.

P8.4 does not implement backend persistence. No template enrollment, commit, overwrite or deletion is permitted in this test stage.

## Local setup

From PowerShell:

```powershell
cd "D:\DIY PROJECT\A.T.O.M\Enrolment Device\ENROLLMENT-DEVICE\apps\enrollment-web"
npm install
npm run build
npm run dev
```

Open the localhost URL printed by Vite in Chrome or Edge desktop. Web Serial and Web Crypto require a secure context; localhost qualifies.

## Test matrix

| ID | Test | Expected result |
|---|---|---|
| P8.4-A | `npm run build` | TypeScript and Vite build succeed |
| P8.4-B | Open app without USB | UI loads and reports device offline |
| P8.4-C | Connect ESP32-C3 | Browser port chooser opens; 115200 baud |
| P8.4-D | HELLO handshake | Device identity and protocol 1.0 shown |
| P8.4-E | Refresh device status | Count and slot status are read-only and match sensor |
| P8.4-F | Export occupied slot 1 | Four chunks reassembled; 1536 bytes; CRC32 matches |
| P8.4-G | Export occupied slot 2 | Four chunks reassembled; 1536 bytes; CRC32 matches |
| P8.4-H | Disconnect USB | Session closes and in-memory template buffer is zeroed |
| P8.4-I | Clear biometric buffer | Current verified buffer is zeroed and result details are cleared |
| P8.4-J | Inspect browser/serial logs | No Base64 or raw biometric payload appears |
| P8.4-K | Re-check R503 count/slots | Count remains 2; slots 1/2 occupied; slot 3 empty |

Expected values from the completed P8.2/P8.3 hardware test:
- Slot 1 CRC32: `0xFDF00704`.
- Slot 2 CRC32: `0x565EAE98`.
- Template length: 1536 bytes.
- Chunking: 4 × 384 bytes.

A SHA-256 value is calculated by the app and shown for future API/database comparison. It is not expected to be a fixed literal until the actual hardware export is run in this app.

## Safety checks

- Use only the existing occupied test slots 1 and 2.
- Do not press or add any `ENROLL_COMMIT` action.
- Do not call sensor store, overwrite, delete, or database-clear functions.
- The app must not write biometric bytes to localStorage, IndexedDB, logs, or downloads.
- Operator metadata remains local UI state until the later API stage.
- Browser buffer zeroing is best-effort; it cannot guarantee erasure of all runtime-managed copies.

## Reporting

Send:
1. Full `npm run build` output.
2. Browser result for connection/HELLO.
3. Export result for slot 1 and slot 2 (CRC32 and SHA-256 only; never paste biometric bytes).
4. Final read-only sensor integrity check: count, slots 1/2/3.

Do not mark P8.4 hardware PASS until the browser application has passed the matrix above.
