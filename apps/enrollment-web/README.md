# A.T.O.M. Enrollment Web — P8.5

React + Vite + TypeScript front-end for the ESP32-C3 Enrollment Device. The P8.4 browser-to-device export workflow passed on R503 slots 1 and 2. P8.5 adds local API persistence through the Node.js + TypeScript backend and XAMPP MySQL/MariaDB. The user confirmed the React save workflow successfully inserted enrollment/template data into the database.

## Requirements

- Node.js 20.19+ or 22.12+ recommended by the current Vite toolchain.
- Chrome or Microsoft Edge desktop with Web Serial support.
- Enrollment Device firmware P8 connected by USB.
- USB CDC protocol at 115200 baud.
- Local API running at `http://127.0.0.1:3001`.
- XAMPP MySQL/MariaDB running with database `atomic_enrollment`.

## Run locally

From this directory:

```powershell
npm install
npm run dev
```

Open the localhost URL printed by Vite. Web Serial requires a secure context; localhost is supported. Select **Connect USB device** and choose the ESP32-C3 serial device in the browser prompt.

The API base URL defaults to `http://127.0.0.1:3001`. To override it, create `.env.local` in this directory:

```env
VITE_API_BASE_URL=http://127.0.0.1:3001
```

## Enrollment workflow

1. Start the local API and confirm `GET /health` reports database connected.
2. Start the React app and connect the ESP32-C3 over USB.
3. Enter operator name and SIM validity date.
4. Select an occupied R503 slot and click **Export & verify**.
5. After CRC32 and SHA-256 verification succeeds, click **Save enrollment to database**.
6. The API independently checks the Base64 payload, exact 1536-byte length, CRC32 and SHA-256 before inserting the operator, binary template and audit event in one SQL transaction.
7. On successful save, the browser's retained template byte buffer is zeroed and released. The UI retains only non-biometric verification metadata and returned database IDs.

## Build check

```powershell
npm run build
npm run preview
```

## Device communication boundary

- `src/lib/protocol.ts` remains the USB CDC/Web Serial transport and JSON Lines protocol client.
- `src/lib/templateExport.ts` remains the R503 read-only export, chunk reassembly and integrity-validation pipeline.
- `src/lib/api.ts` is a separate HTTP client for the local enrollment API.
- API/database code must not be placed in the USB protocol or fingerprint export modules.

## Privacy and safety

- Biometric bytes are never written to localStorage or IndexedDB and are not printed in UI or serial logs.
- The API stores the exact 1536-byte R503 template in MySQL/MariaDB `VARBINARY(1536)`.
- Normal list/detail API responses contain metadata only. The explicit template retrieval route is reserved for P8.6 integrity testing.
- Do not add sensor-side enrollment commit, template overwrite or delete operations.
- Browser memory zeroing is best-effort and cannot guarantee removal of runtime-managed copies.
- The local API is unauthenticated in this development milestone and must remain bound to localhost. Do not expose it to a LAN or public network.

## Current validation status — 15 December 2026

- P8.4 device export: PASS for tested core workflow, slots 1 and 2.
- P8.5 backend TypeScript typecheck/build: user-confirmed PASS.
- P8.5 API health: user-confirmed `status=ok`, `database=connected`.
- P8.5 React-to-API save: user-confirmed PASS after local CORS configuration allowed both `127.0.0.1:5173` and `localhost:5173`.
- P8.6 retrieval script: user supplied `P8_6_RESULT: 'PASS'` for returned length/CRC32/SHA-256 compared with API-returned metadata. SQL query confirmed operator/template linkage, 1536-byte format, slot-1 CRC32, source slot and `ENROLLMENT_STORED` audit event. phpMyAdmin truncated the displayed SHA-256 HEX value.

The P8.5 save path is confirmed for the exercised workflow. Do not describe the complete P8.6 round-trip as closed until the remaining metadata/original-digest evidence is confirmed. The frontend production build for the final integrated revision has not been separately evidenced in the supplied logs.
