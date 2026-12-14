# P7 Firmware Stabilization Source

This directory is the isolated P7 stabilization copy of the validated P6 protocol firmware. P7 changes are kept here so the P6 baseline under `src/protocol/` remains unchanged.

## Structure

The existing P6 module directory labels are retained because P7 stabilizes those modules rather than introducing new product features. P7-specific changes include:

- Explicit host session activation/deactivation around successful HELLO and USB CDC disconnect.
- Reset of volatile enrollment and pending session-event state at session boundaries.
- Central authorization gate before commands can access protocol services or the R503.
- R503 bounded recovery using UART restart, password verification, and parameter read.
- Non-fatal R503 Aura LED command diagnostics.
- Consistent template-slot boundary validation.

The OLED currently provides boot-time status only. Its initialized state is not a continuous runtime health signal.

## Build

```powershell
pio run -e p7
pio run -e p6
```

The P7 environment selects this directory only. P6 continues to select `src/protocol/`.

## Safety boundaries

USB disconnect and R503 recovery must clear only volatile state. Recovery must not read, create, load, store, overwrite, or delete fingerprint templates. Preserve existing fingerprint templates in slots 1 and 2. No firmware upload or persistent operation is authorized by a successful build.
