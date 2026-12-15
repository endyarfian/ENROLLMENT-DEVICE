# P8.5 — Local Enrollment API and SQL Database

## Database decision

P8.5 uses **MySQL/MariaDB from XAMPP**. The schema uses InnoDB, `utf8mb4`, `VARBINARY(1536)` and foreign keys.

Database name: `atomic_enrollment`.

## Create the database

1. Start **MySQL** in the XAMPP Control Panel.
2. Open phpMyAdmin (usually `http://localhost/phpmyadmin`).
3. Open the **Import** tab.
4. For a new database, import [`database/schema.sql`](./database/schema.sql).
5. For an existing P8 database, back it up and run [`database/migrations/002_two_finger_enrollment.sql`](./database/migrations/002_two_finger_enrollment.sql) exactly once. Review its preflight query first; it must return no operator with more than one legacy template.
6. Confirm that `enrollment_operators` contains `enrollment_status` and `biometric_templates` contains `finger_position` plus the unique operator/position key.

The SQL file creates the database if it does not exist.

## Tables

- `enrollment_operators`: operator name, SIM validity date, active/suspended status, `enrollment_status` (incomplete/complete) and timestamps.
- `biometric_templates`: one independently verified R503 template per finger position (`RIGHT_THUMB` or `LEFT_THUMB`), exact bytes in `VARBINARY(1536)`, format, CRC32, SHA-256, source device ID/slot and creation timestamp. A unique key prevents duplicate finger positions for one operator.
- `enrollment_audit_logs`: enrollment event, operator/template references, source device/slot, request ID and non-biometric details. It never stores raw template bytes.

## Run the API locally

Requirements: Node.js 20.19+ or 22.12+, and XAMPP MySQL/MariaDB running.

From PowerShell:

```powershell
cd "D:\DIY PROJECT\A.T.O.M\Enrolment Device\ENROLLMENT-DEVICE\apps\enrollment-api"
npm install
Copy-Item .env.example .env
```

Edit `.env` to match the XAMPP MySQL settings. The defaults assume host `127.0.0.1`, port `3306`, user `root`, empty password and database `atomic_enrollment`. If you configured a MySQL root password, set `DB_PASSWORD`.

Start the development API:

```powershell
npm run dev
```

The API binds to `127.0.0.1:3001` by default. Check database connectivity at [`http://127.0.0.1:3001/health`](http://127.0.0.1:3001/health).

Type-check and production build:

```powershell
npm run typecheck
npm run build
npm start
```

Do not commit `.env`; it is ignored by Git. Keep the API bound to localhost for this unauthenticated development stage.

## API contract

React must call this API; it must never connect directly to MySQL/MariaDB.

### `POST /api/v1/enrollments`

Accepts operator metadata and an already-exported template. Example shape (the Base64 value below is deliberately a placeholder, not a valid template):

```json
{
  "operator": {
    "name": "Example Operator",
    "sim_valid_until": "2027-12-31"
  },
  "finger_position": "RIGHT_THUMB",
  "source": {
    "device_id": null,
    "slot": 1
  },
  "template": {
    "encoding": "base64",
    "format": "r503-template-1536-byte-v1",
    "length": 1536,
    "crc32": "FDF00704",
    "sha256": "<64 hexadecimal characters>",
    "data": "<Base64 encoding of exactly 1536 bytes>"
  }
}
```

The first POST creates the operator and stores `RIGHT_THUMB`. The second POST sends the returned `operator.id`, the same operator metadata and `finger_position: "LEFT_THUMB"`; it adds the left template to that same operator. The API rejects a left thumb before a right thumb, duplicate positions, and changed operator metadata. `enrollment_status` stays `incomplete` after the first template and becomes `complete` only after both positions exist. The API independently validates Base64, exact byte length, CRC32 and SHA-256. Each POST inserts the template and audit event in one SQL transaction and returns IDs plus metadata only. It does not return stored template bytes in the POST response.

### Read endpoints

- `GET /api/v1/enrollments` — list up to 100 records with operator metadata and template count; no template bytes.
- `GET /api/v1/enrollments/:id` — operator and both template metadata records, including `finger_position`; no template bytes.
- `GET /api/v1/enrollments/:id/template?finger_position=RIGHT_THUMB` — retrieves the right-thumb template.
- `GET /api/v1/enrollments/:id/template?finger_position=LEFT_THUMB` — retrieves the left-thumb template.
- Omitting `finger_position` returns the right thumb first for backward compatibility. Template retrieval returns Base64 with length, format, CRC32 and SHA-256. These explicit endpoints are intended for controlled read-back/integrity testing and trusted integration, not normal list/detail UI.

### Health

- `GET /health` — reports API and database connectivity.

All SQL values are parameterized. Request bodies and biometric payloads are not written to logs. The API clears its in-memory decoded template buffer after the request handler completes.

## P8.5 safety and privacy constraints

- Only persist templates already exported and verified by the browser workflow.
- Every operator must have exactly one RIGHT_THUMB and one LEFT_THUMB record before `enrollment_status` becomes `complete`.
- Existing single-template records are migrated as RIGHT_THUMB; their enrollment status remains incomplete until a LEFT_THUMB is added.
- Do not add sensor-side store, overwrite, delete or enrollment-commit commands.
- Do not print Base64 template data or raw biometric bytes in logs.
- Do not include template bytes in normal list/detail responses.
- Keep R503 slots 1 and 2 unchanged during P8.5.
- This is a local development implementation, not production biometric security. Authentication, encryption at rest, key management, access policy, retention and deployment hardening remain separate requirements.

## Current status

- SQL schema and Node.js + TypeScript API are committed.
- User-confirmed local validation: API typecheck and production build passed; `GET /health` reported database connected.
- User-confirmed P8.5: React successfully saved an enrollment into the XAMPP MySQL database after the frontend/backend CORS origin configuration was corrected.
- P8.6 retrieval and independent integrity verification remain pending.

See [P8.6 database retrieval test](../../tests/P8-Data-communication/P8.6-database-retrieval.md) for the safe read-back procedure. The `tests/P8-Data-communication` directory is newly established by this test document.
