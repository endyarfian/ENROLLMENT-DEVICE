# P8.8 — Two-Finger Batch Enrollment

## Objective

One Start Enrollment → capture RIGHT_THUMB → capture LEFT_THUMB → one Save Enrollment → one SQL transaction → verify cleanup of both R503 temporary slots.

Both fingers are equal authentication credentials. RIGHT_THUMB is the required capture order only.

## Design contract

1. Start Enrollment is pressed once and operator metadata is entered once.
2. RIGHT_THUMB is captured twice, matched, stored in a temporary R503 slot, exported and integrity-verified. No database write occurs yet.
3. Firmware prepares a second free temporary slot without releasing the first committed temporary slot.
4. LEFT_THUMB is captured twice, matched, stored in a different temporary R503 slot, exported and integrity-verified.
5. Save Enrollment is enabled only when both finger templates are present and verified.
6. Dashboard sends one `POST /api/v1/enrollments/batch` with both templates, both source slots, operator metadata and a per-session request UUID.
7. API validates both templates, inserts one operator, both template rows, marks the operator complete and inserts one batch audit event inside one SQL transaction.
8. If any SQL step fails, the transaction rolls back. No temporary R503 slot is deleted on database failure.
9. After API confirmation, dashboard deletes each authorized temporary slot and independently verifies it empty. Final success is displayed only after both cleanups pass.
10. If cleanup partially fails, retry only remaining cleanup. Do not submit a second batch POST.
11. The request UUID is random, per-session and retained in browser session storage for idempotent retry/recovery; it contains no biometric data.
12. ESP32 NVS tracks up to two temporary slot markers. Slots 1 and 2 remain protected.

## Preconditions and safety

- Existing database includes the P8.7 two-finger schema/migration.
- Back up the database before running a new database regression.
- Use a dedicated test operator.
- Confirm slots 1 and 2 remain protected; temporary allocation begins at slot 3.
- API must remain bound to loopback; it is unauthenticated and must not be exposed to LAN/public networks.
- Never print, screenshot or paste raw biometric templates, Base64 payloads or SQL `template_data`.
- Do not run erase/recovery firmware as part of this test.

## Positive test sequence

1. Connect ESP32-C3 and confirm USB handshake and sensor readiness.
2. Enter operator metadata and press Start Enrollment once.
3. Capture RIGHT_THUMB: place, lift, place the same finger again, then remove it.
4. Confirm right-thumb capture/match/export and integrity verification.
5. Confirm no database row has been inserted yet.
6. Confirm a second distinct temporary slot is prepared while the first remains tracked.
7. Capture LEFT_THUMB using the same two-capture and finger-removal sequence.
8. Confirm left-thumb export and integrity verification; both finger results must be present.
9. Press Save Enrollment once.
10. Confirm one operator and two template rows are committed, with `enrollment_status=complete`.
11. Confirm both temporary R503 slots are deleted and independently verified empty.
12. Confirm final success appears only after both cleanup checks.
13. Read operator metadata and verify exactly RIGHT_THUMB and LEFT_THUMB are linked to the same operator.
14. Retrieve each finger through the controlled read-back endpoint and compare length, CRC32 and SHA-256 without exposing template bytes.

## Negative and recovery cases

- **RIGHT_THUMB mismatch:** abort the entire session; clear browser state; verify all authorized temporary slots empty; no database rows.
- **LEFT_THUMB mismatch:** abort the entire session, including the previously captured RIGHT_THUMB temporary template; verify both tracked slots empty; no database rows.
- **Cleanup failure after mismatch/cancel:** keep Start Enrollment disabled until every tracked temporary slot is verified empty.
- **Cancel after one or both captures:** delete and verify all tracked temporary templates; no database record.
- **Database validation/SQL failure:** transaction rolls back; retain sensor temporary templates for retry.
- **Lost API response after commit:** retry with the same request UUID; return the existing batch result, not a duplicate operator.
- **Partial post-commit cleanup:** retain DB confirmation, retry only the remaining slot, and never repeat batch persistence.
- **USB disconnect/reboot:** recover the NVS-backed temporary slot list and reconcile against the batch request UUID before cleanup/retry.
- **Protected slots:** slot 1 and slot 2 are never allocated, overwritten or deleted.
- **Missing/duplicate finger:** API rejects the batch; no partial operator/template transaction.
- **Fingerprint mismatch on either finger:** cancel the whole session; never keep one captured finger as a partial enrollment.

## Metadata-only SQL verification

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

Audit verification:

```sql
SELECT event_type, operator_id, request_id, details, created_at
FROM enrollment_audit_logs
WHERE operator_id = <TEST_OPERATOR_ID>
  AND event_type = 'ENROLLMENT_BATCH_STORED';
```

Never select or display `template_data`.

## Pass criteria

- One Start action captures both fingers in the required order.
- No DB row is created after only the right-thumb capture.
- Exactly one operator row and two template rows are committed in one batch transaction.
- Both template integrity records are valid and source slots are distinct.
- Operator becomes complete only when both templates commit.
- Both temporary R503 slots are verified empty after database commit.
- Partial cleanup retry does not duplicate database records.
- API retry with the same request UUID is idempotent.
- Slots 1 and 2 remain unchanged.

## Verification record — 15 December 2026

**USER-CONFIRMED STABLE**

The user physically exercised the updated P8.8 workflow and confirmed that it behaves as expected. Treat P8.8 as the accepted regression baseline.

The P8.8 source baseline commit is `12d3e79001752ec29952e669d51f4fe8d73e06b8`. Latest completed GitHub Actions [run #64](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49551680344) passed all three build jobs after a documentation-only update to the versioned release workspace. Run #63 also passed for the source baseline:
- ESP32-C3 P8 PlatformIO build.
- React dashboard production build.
- Node.js API typecheck and production build.

CI does not replace physical validation; the hardware confirmation above is separately user-supplied. The Sensor #1 initialization issue is tracked separately in [project status](../../../docs/project-status.md) and must not be interpreted as proof that Sensor #1 is repaired.

