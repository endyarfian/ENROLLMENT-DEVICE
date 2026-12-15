# P8.7 — Two-Finger Enrollment Verification

## Objective

Verify that RIGHT_THUMB and LEFT_THUMB are independently captured, exported, persisted and cleaned, while remaining linked to one operator identity. Both fingerprints must have equal authentication authority.

## Preconditions

- Apply \`release/src/1.0.0/apps/enrollment-api/database/migrations/002_two_finger_enrollment.sql\` to an existing database, or import the updated \`schema.sql\` into a clean database.
- Back up the database before migration.
- Confirm the migration preflight query returns no operator with more than one legacy template.
- Use a dedicated test operator and a connected ESP32-C3 / R503.
- Do not use or overwrite sensor slots 1 and 2. Temporary allocation must start at slot 3.
- Keep the API bound to localhost; do not expose it to LAN/public networks.

## Test sequence

1. Connect the Enrollment Device and confirm the USB handshake and R503 readiness.
2. Start enrollment and enter one operator name plus SIM validity.
3. Capture RIGHT_THUMB: place, lift, place the same finger again, then remove it.
4. Confirm the two captures match, export the temporary template and verify 1536-byte length, CRC32 and SHA-256.
5. Save to the database. Confirm one operator ID is returned, one RIGHT_THUMB template is stored, and \`enrollment_status = incomplete\`.
6. Confirm the temporary R503 slot is deleted and the index table verifies it empty.
7. Start the next enrollment stage without changing operator metadata.
8. Capture LEFT_THUMB using the same two-capture and finger-removal sequence.
9. Save the second template. Confirm the returned operator ID is identical to step 5 and the template position is LEFT_THUMB.
10. Confirm \`enrollment_status = complete\` and the temporary R503 slot is deleted and verified empty.
11. Read operator detail and confirm exactly two metadata rows exist: RIGHT_THUMB and LEFT_THUMB.
12. Retrieve each template separately using \`?finger_position=RIGHT_THUMB\` and \`?finger_position=LEFT_THUMB\`; independently compare length, CRC32 and SHA-256 without printing or sharing raw template bytes.
13. Confirm audit records identify the corresponding finger position and both rows reference the same operator.

## Negative tests

- Attempt LEFT_THUMB as the first template: API must reject with \`RIGHT_THUMB_REQUIRED\`.
- Attempt a second RIGHT_THUMB for the same operator: API must reject with \`FINGER_ALREADY_ENROLLED\`.
- Attempt LEFT_THUMB with changed operator name or SIM validity: API must reject with \`OPERATOR_METADATA_MISMATCH\`.
- Cause the second capture to mismatch: dashboard/firmware must reset only the current capture stage; the saved RIGHT_THUMB database record must remain unchanged.
- Simulate temporary sensor cleanup failure after database save: dashboard must not show final success and must offer cleanup retry without posting the same template again.
- Cancel during the left-thumb stage: preserve the already-saved right-thumb database record and allow the left stage to be resumed.

## SQL metadata-only verification

\`\`\`sql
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
\`\`\`

Do not select or display \`template_data\`. This test is metadata/integrity verification only.

## Pass criteria

- Exactly one operator record exists for the test operator.
- Exactly two template records exist for that operator, one per allowed finger position.
- The two records have independent valid integrity metadata.
- Operator enrollment status is complete only after both records exist.
- Both positions can be retrieved independently by the API.
- Temporary R503 storage is empty after each successful database persistence.
- Slots 1 and 2 remain unchanged.
- Final dashboard success is shown only after LEFT_THUMB persistence and verified sensor cleanup.

## Current verification state

**P8.7 — PASS (user-confirmed, 15 December 2026).** User confirmed the exercised two-finger sequential workflow succeeded: RIGHT_THUMB and LEFT_THUMB were saved under one operator, the operator became `complete`, and each temporary R503 template was cleaned and verified after its individual database save. This result applies to the sequential-save workflow described in this document; it does not validate the later Two-Finger Batch Enrollment workflow, which is tracked separately as P8.8.
