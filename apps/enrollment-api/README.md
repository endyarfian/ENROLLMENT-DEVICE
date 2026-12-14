# P8.5 — Local Enrollment API and SQL Database

## Database decision

P8.5 uses **MySQL/MariaDB from XAMPP** instead of PostgreSQL. The schema uses InnoDB, `utf8mb4`, standard SQL DDL, `VARBINARY`, and foreign keys, and is intended to work with the MariaDB version bundled with current XAMPP releases.

Database name: `atomic_enrollment`.

## Create the database

1. Start **MySQL** in the XAMPP Control Panel.
2. Open phpMyAdmin (usually `http://localhost/phpmyadmin`).
3. Open the **Import** tab.
4. Import [`database/schema.sql`](./database/schema.sql).
5. Confirm that database `atomic_enrollment` contains:
   - `enrollment_operators`
   - `biometric_templates`
   - `enrollment_audit_logs`

The SQL file also creates the database, so it can be imported while another database is selected.

## Tables

### `enrollment_operators`

Stores operator identity metadata: name, SIM validity date, active/suspended status and timestamps.

### `biometric_templates`

Stores the exact R503 1536-byte template in `VARBINARY(1536)`, plus its format, CRC32, SHA-256, source device ID and source sensor slot. It references an operator row. Template bytes must never be included in ordinary list/detail API responses.

### `enrollment_audit_logs`

Records API enrollment events and source metadata. It intentionally does not store raw biometric bytes. Operator/template references become NULL if a referenced record is ever removed, preserving the audit row.

## Initial API contract

The React app will call a local Node.js + TypeScript API. It must never connect directly to MySQL/MariaDB.

- `POST /api/v1/enrollments` — validate operator fields and a Base64-encoded template, independently verify its 1536-byte length, CRC32 and SHA-256, then insert operator, template and audit event in one SQL transaction.
- `GET /api/v1/enrollments` — list operator/template metadata only; never return template bytes.
- `GET /api/v1/enrollments/:id` — retrieve one enrollment's metadata only.
- `GET /api/v1/enrollments/:id/template` — explicit binary-retrieval route for P8.6 integrity testing; returns Base64 plus stored hashes. This route is not used by normal list/detail screens.

SQL statements must be parameterized. Database credentials belong only in the backend environment file and must not be committed.

## P8.5 safety and privacy constraints

- Only persist templates already exported and verified by the P8.4 browser workflow.
- Do not add sensor-side store, overwrite, delete or enrollment-commit commands.
- Do not print Base64 template data or raw biometric bytes in logs.
- Do not include template bytes in normal list/detail responses.
- Keep the R503 slots 1 and 2 unchanged during P8.5.
- This is a local development implementation, not production biometric security. Authentication, encryption at rest, key management, access policy, retention and deployment hardening remain separate requirements.

## Current status

The SQL schema and API contract are the first P8.5 implementation deliverables. API implementation, XAMPP import verification and React-to-API integration remain pending until tested locally.
