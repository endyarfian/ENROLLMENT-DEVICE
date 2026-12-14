# P7.6 — Release Build Verification

## Objective
Verify reproducible P6 baseline and P7 release candidate builds.

## Required commands
```powershell
pio run -e p6
pio run -e p7
```

## Checklist
- [ ] P6 baseline build succeeds.
- [ ] P7 stabilization build succeeds.
- [ ] No unexpected source files are compiled.
- [ ] Record PlatformIO, framework, board, and library versions.
- [ ] Record complete build output and firmware artifact details.
- [ ] Confirm default environment remains P6 before release approval.

## Result
Status: NOT RUN.

A successful compile does not authorize firmware upload and does not replace hardware regression testing.
