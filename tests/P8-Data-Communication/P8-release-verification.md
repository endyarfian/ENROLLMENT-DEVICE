# P8 Release Verification — 15 December 2026

## Purpose and scope

This report closes the documentation and static configuration review for the Enrolment Device 1.0 P8 data-communication milestone. The user's responsibility is the hardware-to-database communication path:

`GROW R503 → ESP32-C3 → USB CDC → React test frontend → local Node.js API → XAMPP MySQL/MariaDB`.

Operator lifecycle, SIM-expiry business policy, duplicate enrollment rules, operator status management, dashboard workflows and Fleet Device assignment are outside this milestone.

## Evidence-based stage summary

| Stage | Scope | Result |
|---|---|---|
| P8.1 | R503 export feasibility and 1536-byte template format | PASS |
| P8.2 | Firmware read-only export for slots 1 and 2 | HARDWARE PASS |
| P8.3 | HTML Web Serial host reassembly and CRC32 | PASS |
| P8.4 | React Web Serial export and integrity calculation | PASS for tested core workflow |
| P8.5 | React → API → XAMPP MySQL save | USER-CONFIRMED PASS |
| P8.6 | API/database read-back | Script PASS against API-returned metadata; final SQL/audit and original-digest comparison pending |

### P8.2/P8.3 observed values

- Template length: 1536 bytes per occupied slot.
- Sensor packet payload: 128 bytes; 12 sensor packets.
- USB transfer: 4 chunks × 384 bytes.
- Slot 1 CRC32: `0xFDF00704`.
- Slot 2 CRC32: `0x565EAE98`.
- Firmware transfer cache released after each export.
- No sensor store, overwrite, commit or delete operation occurred.

### P8.5 database path

- API source: `apps/enrollment-api/`.
- Database: XAMPP MySQL/MariaDB, `atomic_enrollment`.
- Template storage: `VARBINARY(1536)`.
- Backend TypeScript typecheck/build and `GET /health` database connectivity were confirmed by user.
- React save succeeded after local CORS `WEB_ORIGIN` was configured to allow both Vite origins:
  `http://127.0.0.1:5173,http://localhost:5173`.
- The API is unauthenticated and must remain bound to `127.0.0.1` for this development milestone.

### P8.6 evidence boundary

The user supplied `P8_6_RESULT: 'PASS'` from the PowerShell retrieval script. The script computes the retrieved byte length, CRC32 and SHA-256 and compares them with metadata returned by the API. This is a successful script result for those checks, but it does not alone establish direct equality with the original React pre-save digests.

The SQL metadata query confirms operator 1 (`paijo`) is linked to template 1, length 1536, format `r503-template-1536-byte-v1`, CRC32 `FDF00704` (matching slot-1 export `0xFDF00704`), source slot 1 and `ENROLLMENT_STORED` audit event with a request UUID. The SHA-256 field is populated, but phpMyAdmin truncated the HEX display. Never request or share `template_data`, Base64 or raw biometric bytes. P8.6 is PASS for the exercised checks.

## Static source/configuration review

Reviewed on GitHub `main`:

- `platformio.ini`: `default_envs = p6` remains unchanged. P8 remains an explicit environment and does not replace P6 as the default.
- `apps/enrollment-api/src/server.ts`: API binds to `127.0.0.1` by default; CORS uses configured origins; request JSON body is bounded to 12 KB; SQL writes use parameterized statements and a transaction; normal list/detail routes do not return template bytes; template retrieval is an explicit P8.6 route.
- `apps/enrollment-api/src/db.ts`: database access is server-side through a bounded MySQL connection pool.
- `apps/enrollment-api/src/integrity.ts`: strict canonical Base64 check, exact 1536-byte check, independent CRC32 and SHA-256 validation.
- `apps/enrollment-api/database/schema.sql`: InnoDB tables, operator/template foreign key, binary template column `VARBINARY(1536)`, SHA-256 `BINARY(32)`, CRC32 and audit metadata.
- `apps/enrollment-api/.gitignore`: ignores `.env` and environment-specific files while allowing `.env.example`.
- `apps/enrollment-web/src/lib/templateExport.ts`: validates export metadata and chunk boundaries, reassembles exactly 1536 bytes, checks CRC32, calculates SHA-256 and requests firmware cache release in a `finally` block.
- `apps/enrollment-web/src/lib/api.ts`: HTTP API client is separate from the USB protocol/export modules.
- `apps/enrollment-web/src/App.tsx`: source slot is taken from export metadata; successful save zeroes the retained browser byte buffer; disconnect/clear paths also clear it.

## Static review limitations and operational cautions

- This is a source/configuration review, not a fresh local build, live API test, database query or hardware test. Existing test results remain user-supplied evidence.
- The final integrated React production build has not been separately evidenced in the supplied logs.
- `API_HOST` and `DB_HOST` are configurable. Keep both on loopback (`127.0.0.1`) for local development. Do not change API host to `0.0.0.0` or expose port 3001 to a LAN/public network.
- The API has no authentication. It is suitable only for controlled localhost testing, not shared or production deployment.
- The P8.6 template retrieval endpoint intentionally returns Base64 for the integrity test. Do not expose this endpoint beyond localhost or include its response payload in logs/screenshots.
- JavaScript strings such as Base64 cannot be reliably zeroed; clearing the Uint8Array is best-effort and does not guarantee erasure of all runtime-managed copies.
- SHA-256 checks integrity, not confidentiality or authenticity.
- No firmware upload or persistent sensor operation was performed as part of this documentation review.

## Release disposition

**P8.1–P8.6 are PASS for the documented and exercised test scopes.** P8.6 read-back script and SQL metadata/audit query both passed the checks described above. The full SHA-256 HEX value was truncated in the phpMyAdmin display, but the script independently reported SHA-256 verification against API-returned metadata.

No P9 business-feature milestone is required for the user's stated responsibility. After the remaining P8.6 evidence is reviewed, this device communication scope can be handed off as complete.

## Safety gates

- Preserve R503 slots 1 and 2.
- Do not run `ENROLL_COMMIT`, sensor store, overwrite, delete or database-clear operations during release verification.
- Do not upload firmware without fresh explicit approval.
- Keep `default_envs = p6`.
