# P8.5 — Local API and XAMPP MySQL Persistence

**Result: PASS for the exercised local database-save workflow.**

## Components

- API source: `apps/enrollment-api/`.
- Front-end: `apps/enrollment-web/`.
- Database: XAMPP MySQL/MariaDB, `atomic_enrollment`.
- SQL schema: `apps/enrollment-api/database/schema.sql`.
- API listens on `127.0.0.1:3001`; Vite uses `127.0.0.1:5173`.

## Confirmed checks

- Backend TypeScript typecheck: PASS (user supplied).
- Backend production build: PASS (user supplied).
- `GET /health`: `status=ok`, `database=connected`.
- CORS: local `.env` configured with:
  `WEB_ORIGIN=http://127.0.0.1:5173,http://localhost:5173`.
- Backend restarted after CORS change.
- User confirmed React successfully submitted an enrollment and the data/template appeared in the MySQL database.

## Data handling

- API validates 1536-byte R503 template, CRC32 and SHA-256 before insert.
- Operator, template and audit records are inserted transactionally.
- Template bytes are stored in `VARBINARY(1536)`.
- Ordinary list/detail endpoints omit biometric bytes.
- API is unauthenticated in this development stage; keep it bound to localhost and do not expose it to LAN/public networks.

## Scope boundary

P8.5 proves the exercised save path. It does not prove that the exact template bytes can be retrieved intact. Retrieval and independent length/CRC32/SHA-256 comparison are P8.6.
