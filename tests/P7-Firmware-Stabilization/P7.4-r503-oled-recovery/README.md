# P7.4 — R503, OLED & Error Recovery Audit

**Status:** R503 bounded recovery and LED diagnostics implemented; OLED boot-only limitation documented; P6/P7 build and hardware verification pending.

The detailed findings and remediation are recorded in [AUDIT-REPORT.md](./AUDIT-REPORT.md).

## Source remediation

- R503 recovery is triggered after three consecutive unexpected image-read errors.
- Recovery is rate-limited to one attempt every 5 seconds.
- Recovery restarts UART and performs only `verifyPassword()` and `getParameters()`; sensor readiness returns only after both succeed.
- LED command outcome is exposed through `GET_STATUS.r503_led`: `unknown`, `ok`, or `error`.
- LED diagnostics are non-fatal and do not gate enrollment.
- Slot validation uses the inclusive sensor capacity bound; application slot 0 remains reserved.
- OLED remains a boot-only status display. `oledReady` means initialization succeeded at boot, not continuous panel health.

## Verification

Run both builds:

```powershell
pio run -e p7
pio run -e p6
```

Hardware recovery tests require explicit upload authorization. Preserve templates 1 and 2. No template commit, overwrite, deletion, or database clear is permitted during recovery testing.
