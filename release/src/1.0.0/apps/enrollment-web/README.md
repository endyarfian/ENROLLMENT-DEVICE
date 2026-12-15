# A.T.O.M. Enrollment Dashboard — 1.0.0 Tuning

React + Vite + TypeScript dashboard for the ESP32-C3 / R503 enrollment device.

## Guided enrollment workflow

1. Connect the ESP32-C3 using USB Web Serial.
2. Select **Start Enrollment**. Firmware prepares an empty temporary sensor slot (allocation begins at slot 3), starts blue breathing LED feedback, and displays the OLED start prompt.
3. Enter the operator name and SIM validity date. The form is enabled only after enrollment starts.
4. Select **Fingerprint Capture**. The dashboard and OLED guide the first right-thumb placement, finger removal, and second placement.
5. Firmware converts both captures, verifies they match with `createModel()`, and stores the model in the reserved temporary R503 slot.
6. Dashboard exports the temporary template, reassembles all four chunks, and verifies length, CRC32, and SHA-256.
7. Select **Save enrollment to database**. The API independently validates and commits the template to MySQL.
8. Only after the API confirms persistence, dashboard sends `ENROLL_DELETE_TEMPORARY`. Firmware restricts deletion to the active temporary slot, verifies the slot is empty, and clears the NVS slot marker.
9. Dashboard reports **Enrollment success.** only after database persistence and sensor cleanup are both confirmed.

If database save fails, the temporary sensor model is retained and the dashboard keeps the verified browser buffer for retry. If cleanup fails after database save, the dashboard shows a cleanup-pending state and offers a cleanup retry without posting a duplicate enrollment. If USB disconnects after capture, the dashboard can re-export the temporary model after reconnect. Database-confirmed cleanup state is retained while the page remains open.

## Commands used by this workflow

- `ENROLL_PREPARE`
- `ENROLL_UI_STATE`
- `GET_STATUS`
- `ENROLL_CAPTURE_FIRST`
- `ENROLL_CAPTURE_SECOND`
- `ENROLL_COMMIT`
- `EXPORT_TEMPLATE`
- `READ_TEMPLATE_CHUNK`
- `END_TEMPLATE_EXPORT`
- `ENROLL_DELETE_TEMPORARY`

## Development

Install dependencies and start the Vite development server:

```bash
npm install
npm run dev
```

Configure `VITE_API_BASE_URL` for the local enrollment API as needed. Use the API only on loopback (`127.0.0.1`) during this prototype phase.

## Verification status

Source implementation is committed in the 1.0.0 tuning workspace. A fresh TypeScript production build, browser test, sensor hardware regression, OLED/LED visual check, and database end-to-end test are still pending. Do not treat this snapshot as a released firmware binary.
