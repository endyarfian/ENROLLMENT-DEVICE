# P8.6 — End-to-End Database Retrieval and Integrity

**Status: PASS for the exercised read-back and SQL metadata/audit checks.**

The user supplied `P8_6_RESULT: 'PASS'` from the PowerShell read-back script. It calculates returned length, CRC32 and SHA-256 and compares them with metadata returned by the API. The subsequent SQL query confirms operator ID 1 (`paijo`) is linked to template ID 1, length 1536, format `r503-template-1536-byte-v1`, CRC32 `FDF00704`, source slot 1, and audit event `ENROLLMENT_STORED` with a request UUID. The CRC32 matches the known slot-1 export value `0xFDF00704`. The SHA-256 database field is populated, but phpMyAdmin truncated its HEX display in the supplied output.

## Objective

Retrieve the exact R503 template saved by P8.5 and prove that the database round-trip preserved all bytes.

## Test procedure

1. Use the operator ID returned by the successful React save.
2. Request `GET http://127.0.0.1:3001/api/v1/enrollments/:id/template`.
3. Decode the response Base64 in a local test script or controlled utility. Never print or paste template bytes.
4. Confirm decoded length is exactly 1536 bytes.
5. Compute CRC32 independently and compare with the pre-save React CRC32.
6. Compute SHA-256 independently and compare with the pre-save React SHA-256.
7. Confirm operator, template and `ENROLLMENT_STORED` audit metadata.
8. Perform read-only R503 checks: count 2; slot 1 occupied; slot 2 occupied; slot 3 empty.

## Expected result

| Check | Expected |
|---|---|
| Retrieved template length | 1536 bytes |
| CRC32 | Exact match with pre-save React value |
| SHA-256 | Exact match with pre-save React value |
| Operator/template/audit metadata | Present and correctly related |
| R503 template count | 2 |
| R503 slots 1 and 2 | Occupied |
| R503 slot 3 | Empty |

## Latest observed result

User-supplied output: `P8_6_RESULT: 'PASS'`.

The script confirms returned byte length, calculated CRC32 and calculated SHA-256 against API-returned metadata. The user's SQL query independently confirmed:
- `operator_id=1`, operator name `paijo`;
- `template_id=1` is related to operator 1;
- `template_length=1536`;
- `template_format=r503-template-1536-byte-v1`;
- stored `crc32=FDF00704`, matching slot-1 export CRC32 `0xFDF00704`;
- `source_slot=1`;
- matching `ENROLLMENT_STORED` audit event and populated request UUID;
- SHA-256 field populated. The full HEX display was truncated by phpMyAdmin.

**P8.6 is PASS for the exercised retrieval/integrity and SQL metadata/audit checks.** Do not repeat the POST save or alter the sensor merely to obtain this evidence.

## Safety

Do not repeat POST save unless necessary. Do not expose Base64/template bytes. Do not modify R503 templates; all sensor checks remain read-only.

## PowerShell verification script

Prerequisites: XAMPP MySQL and the Enrollment API are running at `http://127.0.0.1:3001`. Set the numeric operator ID returned by the successful React save. This script prints metadata only; it never prints Base64 or raw biometric bytes.

```powershell
$env:OPERATOR_ID = "REPLACE_WITH_OPERATOR_ID"

@'
const crypto = require("node:crypto");

(async () => {
  const id = process.env.OPERATOR_ID;
  if (!id || !/^[0-9]+$/.test(id)) throw new Error("Set OPERATOR_ID to the numeric operator ID.");

  const response = await fetch(`http://127.0.0.1:3001/api/v1/enrollments/${id}/template`);
  if (!response.ok) {
    const safeError = await response.json().catch(() => ({}));
    throw new Error(`Retrieval failed: HTTP ${response.status} ${safeError?.error?.code || ""}`);
  }

  const result = await response.json();
  const template = result.data;
  if (!template || template.encoding !== "base64") throw new Error("Unexpected template response.");

  const bytes = Buffer.from(template.data, "base64");
  let crc = 0xffffffff;
  for (const byte of bytes) {
    crc ^= byte;
    for (let bit = 0; bit < 8; bit++) {
      crc = (crc >>> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
    }
  }
  const crc32 = ((crc ^ 0xffffffff) >>> 0).toString(16).padStart(8, "0").toUpperCase();
  const sha256 = crypto.createHash("sha256").update(bytes).digest("hex").toUpperCase();

  const storedCrc32 = String(template.crc32).replace(/^0x/i, "").toUpperCase().padStart(8, "0");
  const storedSha256 = String(template.sha256).toUpperCase();
  const lengthPass = bytes.length === 1536 && Number(template.length) === 1536;
  const crcPass = crc32 === storedCrc32;
  const shaPass = sha256 === storedSha256;

  console.log({
    operator_id: id,
    template_id: template.template_id,
    template_format: template.format,
    returned_length: bytes.length,
    stored_length: Number(template.length),
    calculated_crc32: crc32,
    stored_crc32: storedCrc32,
    calculated_sha256: sha256,
    stored_sha256: storedSha256,
    length_pass: lengthPass,
    crc32_pass: crcPass,
    sha256_pass: shaPass,
    P8_6_RESULT: lengthPass && crcPass && shaPass ? "PASS" : "FAIL"
  });

  bytes.fill(0);
  if (!(lengthPass && crcPass && shaPass)) process.exitCode = 1;
})().catch((error) => {
  console.error(error.message);
  process.exitCode = 1;
});
'@ | node
```

Expected: `returned_length=1536`, `length_pass=true`, `crc32_pass=true`, `sha256_pass=true`, and `P8_6_RESULT=PASS`.

## Verify database metadata and audit record

In phpMyAdmin, select `atomic_enrollment` and run this query using the same numeric operator ID:

```sql
SELECT
    o.id AS operator_id,
    o.operator_name,
    t.id AS template_id,
    t.template_length,
    t.template_format,
    t.crc32,
    HEX(t.sha256) AS sha256,
    t.source_slot,
    a.event_type,
    a.request_id
FROM enrollment_operators o
JOIN biometric_templates t ON t.operator_id = o.id
LEFT JOIN enrollment_audit_logs a
       ON a.operator_id = o.id
      AND a.template_id = t.id
WHERE o.id = REPLACE_WITH_OPERATOR_ID
ORDER BY t.id DESC;
```

Never select, export, screenshot or paste `template_data`. Confirm the expected operator/template relationship and an `ENROLLMENT_STORED` audit event.

For strict end-to-end verification, compare calculated CRC32 and SHA-256 with the values shown by the React verification UI for the same saved template. Database metadata matching alone does not prove a match to the original browser export.
