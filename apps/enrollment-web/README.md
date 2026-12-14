# A.T.O.M. Enrollment Web — P8.5

React + Vite + TypeScript front-end for the ESP32-C3 Enrollment Device. The P8.4 browser-to-device export workflow passed on R503 slots 1 and 2. P8.5 adds local API persistence through the Node.js + TypeScript backend and XAMPP MySQL/MariaDB.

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

## Current validation status

P8.4 device export passed for slots 1 and 2. P8.5 backend source is implemented; the user confirmed the backend TypeScript typecheck/build and `/health` database connection. The React-to-API integration in this revision still requires a fresh frontend build and browser save test. Do not claim persistence is verified until P8.6 retrieval and hash comparison pass.
