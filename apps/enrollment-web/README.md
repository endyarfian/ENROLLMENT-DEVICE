# A.T.O.M. Enrollment Web — P8.4

React + Vite + TypeScript front-end for the ESP32-C3 Enrollment Device. P8.4 core browser-to-device export workflow is validated for R503 slots 1 and 2.

## Requirements

- Node.js 20.19+ or 22.12+ recommended by the current Vite toolchain.
- Chrome or Microsoft Edge desktop with Web Serial support.
- Enrollment Device firmware P8 connected by USB.
- USB CDC protocol at 115200 baud.

## Run locally

From this directory:

\`\`\`powershell
npm install
npm run dev
\`\`\`

Open the localhost URL printed by Vite. Web Serial requires a secure context; localhost is supported. Select **Connect USB device** and choose the ESP32-C3 serial device in the browser prompt.

Build check:

\`\`\`powershell
npm run build
npm run preview
\`\`\`

## Implemented in P8.4

- Web Serial USB connection and protocol 1.0 HELLO handshake.
- Device identity and read-only R503 template count/slot inspection.
- Read-only export using \`EXPORT_TEMPLATE\`, \`READ_TEMPLATE_CHUNK\`, and \`END_TEMPLATE_EXPORT\`.
- Strict metadata, transfer ID, chunk index, offset, length and Base64 validation.
- 1536-byte reassembly, CRC32 verification, and SHA-256 calculation.
- Operator name and SIM-valid-until form fields.
- Biometric bytes remain in browser memory only after successful verification; no localStorage, IndexedDB, download, or raw payload logging.
- Clear biometric buffer action; buffer is also cleared on disconnect/unmount.

## Not implemented yet

- No API calls or PostgreSQL persistence in P8.4.
- Operator metadata is currently local UI state only.
- No enrollment commit, overwrite, template deletion, or sensor database mutation.
- No authentication/authorization or production cryptographic key management.
- This app does not replace the existing \`tests/host-client/index.html\`; that file remains the regression host harness.

## Privacy note

Fingerprint templates are sensitive biometric data. The app never prints Base64 chunks or raw template bytes to the UI log. The verified template is held in a JavaScript \`Uint8Array\` in memory for the next API integration stage and is zeroed on clear/disconnect/unmount. Browser memory zeroing is best-effort and does not guarantee removal of all copies managed internally by the browser/runtime.