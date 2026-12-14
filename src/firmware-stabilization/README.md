# P7 Firmware Stabilization Source

This directory is the isolated P7 working copy of the validated P6 protocol firmware. P7 stabilization changes are developed here so the P6 baseline under `src/protocol/` remains unchanged.

## Structure

The existing P6 module directories are retained because P7 stabilizes these modules rather than introducing a new product feature. The P7-specific lifecycle change is in:

- `P6.1-B-handshake-status/session_manager.*`: explicit session deactivation.
- `p6_main.cpp`: USB CDC disconnect detection and reset of volatile enrollment preparation/capture state.

The source filter for PlatformIO environment `p7` includes this directory only. Shared hardware configuration remains in `include/`.

## Build

```powershell
pio run -e p7
```

P6 baseline remains independently buildable with:

```powershell
pio run -e p6
```

## Safety boundaries

USB disconnect handling clears only volatile session/enrollment state. It must not issue R503 template store, overwrite, delete, or database-clear commands. Existing fingerprint templates must remain unchanged.
