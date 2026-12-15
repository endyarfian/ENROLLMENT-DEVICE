# P8.8 — Two-Finger Batch Enrollment

## Objective

Replace the P8.7 sequential-save interaction with one batch operation:

**One Start Enrollment → capture RIGHT_THUMB → capture LEFT_THUMB → one Save Enrollment → one SQL transaction → verify cleanup of both R503 temporary slots.**

Both fingers are equal authentication credentials. RIGHT_THUMB is the required capture order only.

## Design contract

1. Start Enrollment is pressed once and operator metadata is entered once.
2. RIGHT_THUMB is captured twice, matched, stored in a temporary R503 slot, exported and integrity-verified. No database write occurs.
3. Firmware prepares a second free temporary slot without releasing the first committed temporary slot.
4. LEFT_THUMB is captured twice, matched, stored in a different temporary R503 slot, exported and integrity-verified. No database write occurs.
5. Save Enrollment is enabled only when both finger templates are present and verified.
6. Dashboard sends one `POST /api/v1/enrollments/batch` containing both templates, both source slots, operator metadata and a stable request UUID.
7. API validates both templates, inserts one operator, both template rows, marks the operator `complete`, and inserts one batch audit event inside one SQL transaction.
8. If any SQL step fails, the entire transaction rolls back. No temporary R503 slot is deleted on API/database failure.
9. After API confirmation, dashboard deletes each authorized temporary R503 slot and independently verifies it empty. Final success is displayed only after both cleanups pass.
10. If cleanup partially fails, retain the database confirmation and retry only remaining cleanup. Do not submit a second batch POST.
11. Batch request identity is a random UUID generated once per enrollment session and retained in browser session storage for reload recovery; it contains no biometric data. A retry after a lost response uses the same UUID.
12. ESP32 NVS tracks up to two temporary slot markers. Slots 1 and 2 remain protected.

## Preconditions

- Existing database already has the P8.7 two-finger schema/migration.
- Back up the database before testing.
- Use a dedicated test operator.
- Confirm R503 slots 1 and 2 are occupied/protected and are not selected for allocation or deletion.
- Confirm the API is bound to `127.0.0.1`; do not expose the unauthenticated API to LAN/public networks.
- Do not print, screenshot or paste raw biometric templates, Base64 payloads or `template_data`.

## Positive test

1. Connect the ESP32-C3 and confirm USB handshake and R503 readiness.
2. Enter operator name and SIM validity, then press Start Enrollment exactly once.
3. Capture RIGHT_THUMB: place, lift, place the same finger again, then remove it.
4. Confirm right-thumb capture/match/export succeeds and the dashboard shows its integrity metadata.
5. Confirm no operator or template row has been inserted into MySQL yet.
6. Confirm firmware allocates a second free slot while preserving the right-thumb temporary slot.
7. Capture LEFT_THUMB with the same two-capture and finger-removal sequence.
8. Confirm left-thumb capture/match/export succeeds and the dashboard shows both independent integrity results.
9. Confirm the Save Enrollment button is enabled only now.
10. Press Save Enrollment once.
11. Confirm API returns one operator ID and two template IDs, with `fingerprint_count=2` and `enrollment_status=complete`.
12. Confirm both temporary R503 slots are deleted and independently verified empty.
13. Confirm dashboard shows final success only after both slot verifications pass.
14. Read operator detail and confirm exactly two rows exist: RIGHT_THUMB and LEFT_THUMB, linked to the same operator.
15. Retrieve each finger separately through the existing P8.6 controlled read-back endpoint and compare length, CRC32 and SHA-256 without exposing template bytes.

## Negative and recovery tests

- **Right-thumb mismatch:** fail and cancel the entire enrollment session. Delete the active temporary slot (if created), verify it empty, clear all browser biometric buffers and operator/session metadata, and return to idle with Start Enrollment enabled. No database rows may be created.
- **Left-thumb mismatch after RIGHT_THUMB passed:** fail and cancel the entire enrollment session. Delete BOTH the right-thumb temporary template and the active left-thumb slot if it contains a template; verify every tracked slot empty, clear both browser buffers and operator/session metadata, and return to idle with Start Enrollment enabled. No database rows may be created.
- **Mismatch cleanup failure:** do not enable Start Enrollment while any temporary slot may remain occupied. Keep recovery available, retry cleanup, and enable Start only after every authorized temporary slot is verified empty.
- **Recovery control placement:** verify Recover temporary templates is grouped with the enrollment action buttons and does not appear as a detached full-width action below the button row.
- **Cancel after right capture:** clear the active preparation, delete the right temporary slot, verify empty, and create no database row.
- **Cancel after both captures:** delete both temporary slots and verify each empty; create no database row.
- **Database validation/SQL failure:** transaction must roll back operator, both templates and batch audit event. Both sensor slots remain available for retry.
- **Lost API response after commit:** retry with the same per-session request UUID; API must return the existing batch result rather than create a duplicate operator.
- **First cleanup succeeds, second cleanup fails:** the LEFT_THUMB temporary slot is deleted first (higher allocated slot), leaving RIGHT_THUMB as the unambiguous remaining slot. Do not show final success. Retry only the remaining slot; do not repeat batch persistence.
- **Reload after database commit but before cleanup completes:** use the retained request UUID and `GET /api/v1/enrollments/batch/:requestId` to recover the committed result, then retry cleanup without requiring both template buffers or creating another operator.
- **USB disconnect after capture:** reconnect, inspect NVS-backed temporary slot list, recover/export each committed template, and continue the batch flow.
- **Protected slots:** verify slot 1 and slot 2 are never selected, overwritten or deleted.
- **One template missing:** API must reject the batch and create no partial operator/template records.
- **Capture mismatch on either finger:** must cancel the whole session, never retry only the current finger or preserve the previously captured finger.

## SQL metadata-only verification

```sql
SELECT
  o.id AS operator_id,
  o.operator_name,
  o.enrollment_status,
  t.finger_position,
  t.id AS template_id,
  t.template_length,
  t.crc32,
  HEX(t.sha256) AS sha256,
  t.source_slot,
  t.created_at
FROM enrollment_operators o
LEFT JOIN biometric_templates t ON t.operator_id = o.id
WHERE o.id = <TEST_OPERATOR_ID>
ORDER BY FIELD(t.finger_position, 'RIGHT_THUMB', 'LEFT_THUMB');
```

Verify the batch audit record without selecting biometric bytes:

```sql
SELECT event_type, operator_id, request_id, details, created_at
FROM enrollment_audit_logs
WHERE operator_id = <TEST_OPERATOR_ID>
  AND event_type = 'ENROLLMENT_BATCH_STORED';
```

Never select or display `template_data`.

## Pass criteria

- One Start Enrollment action captures both fingers in the required order.
- No database row is created after only the right-thumb capture.
- Exactly one operator row and exactly two template rows are committed by one batch transaction.
- Both template integrity records are valid and source slots are distinct.
- Operator becomes complete only in the successful two-template transaction.
- Both temporary R503 slots are verified empty after database commit.
- Partial cleanup retry does not duplicate database records.
- API retry with the same request UUID is idempotent.
- Slots 1 and 2 remain unchanged.

## Current verification state

**P8.8 — BATCH SOURCE IMPLEMENTED; MISMATCH-CANCELLATION REGRESSION PATCHED; LATEST CI AND END-TO-END TEST PENDING.** Earlier batch baseline CI run [49522572082](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49522572082) passed the ESP32-C3 P8 PlatformIO build, React dashboard production build, and Node.js API typecheck/production build. The latest dashboard mismatch-cancellation and recovery-control layout commits have not yet been validated by a new CI run. No XAMPP batch transaction test or physical R503 mismatch/cleanup regression has been confirmed. Do not mark P8.8 PASS until the complete positive and negative tests are run.
