# Firmware Source Snapshot — 1.0.0

This directory is the versioned, buildable firmware project snapshot used as the starting point for the 1.0.0 tuning work.

## Included project files

- `platformio.ini` — PlatformIO environments, pinned platform and library dependencies, and source filters.
- `.gitignore` — project ignore rules.
- `include/` — shared firmware headers.
- `src/` — complete firmware source tree, including P6, P7, and P8 implementation sources.

The snapshot preserves the existing PlatformIO configuration, including `default_envs = p6`. Dependencies remain pinned in `platformio.ini`; generated dependency caches and build output are not copied.

## Baseline

- Repository: `endyarfian/ENROLLMENT-DEVICE`
- Branch: `main`
- Source revision: `96a22af7d817ffbbc64d9faa30dff559e01f2e34`
- Firmware identity in source: `1.0.0-dev`
- Version directory: `1.0.0`

## Tuning policy

Make firmware tuning and fixes inside this versioned source snapshot first. Keep the root development source unchanged unless a deliberate synchronization is requested. After review and verification, build the selected PlatformIO environment and place the actual resulting `.bin` artifact in `release/build/1.0.0/`.

Do not change `default_envs`, sensor persistence behavior, or tested P8 communication behavior without an explicit requirement and regression verification.
