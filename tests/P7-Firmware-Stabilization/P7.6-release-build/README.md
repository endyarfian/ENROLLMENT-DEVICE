# P7.6 — Release Build Verification

## Objective
Verify that the P6 baseline and P7 stabilization source compile using the pinned PlatformIO platform and library versions, and that each environment compiles only its intended source tree.

## Verification record — 2026-12-14

The user pulled `main` at commit `3f42065` and ran both commands locally:

```powershell
pio run -e p6
pio run -e p7
```

### Toolchain and dependencies

- Platform: `espressif32@9.0.0`
- Board: `esp32-c3-devkitm-1`
- Arduino framework: `4.0.0`
- Adafruit GFX: `2.0.1`
- Adafruit SSD1306: `2.5.18`
- Adafruit BusIO: `1.17.4`
- Adafruit Fingerprint Sensor Library: `2.1.4`
- ArduinoJson: `7.4.3`

### Results

| Check | P6 | P7 |
|---|---:|---:|
| Compiled source root | `src/protocol/` | `src/firmware-stabilization/` |
| RAM | 15,884 B (4.8%) | 15,884 B (4.8%) |
| Flash | 389,595 B (29.7%) | 390,419 B (29.8%) |
| Build duration | 70.224 s | 72.977 s |
| Firmware image generated | Yes | Yes |
| Result | **PASS** | **PASS** |

The logs show P6 compiling the P6 protocol modules and `p6_main.cpp` from `src/protocol/`. P7 compiles the corresponding stabilization modules from `src/firmware-stabilization/`. No cross-compilation of the other environment's source root is shown.

### Checklist

- [x] P6 baseline build succeeds.
- [x] P7 stabilization build succeeds.
- [x] Build logs show the intended source root for each environment.
- [x] Record PlatformIO platform, framework, board, and library versions.
- [x] Record RAM/flash usage and build duration.
- [x] Confirm default environment remains P6 (configuration unchanged).

## Phase result

**P7.6 build verification: PASS.**

This is a successful compile/image-generation result, not a production release sign-off. It does not prove runtime behavior on the ESP32-C3 or attached OLED/R503 hardware. No firmware upload was performed as part of this verification.

## Remaining gates

- P7.7 hardware regression is pending. It requires explicit user authorization before any firmware upload.
- Preserve fingerprint templates in slots 1 and 2. Do not run persistent enrollment, overwrite, delete, or database-clear operations without explicit authorization.
- Production `device_id` provisioning and firmware release-version policy remain undecided. Keep `1.0.0-dev`, `device_id: null`, and `default_envs = p6` until those decisions and release approval are complete.
