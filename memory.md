# Project Memory — Enrolment Device 1.0 and Fleet Device 2.0

> Purpose: durable handoff/context for future ChatGPT sessions and developers. Treat explicit user decisions and observed hardware results as authoritative. Distinguish confirmed facts from assumptions/proposals. Do not claim a build or upload passed unless its output was actually supplied.

## 1. Project origin and scope

- Repository: https://github.com/endyarfian/ENROLLMENT-DEVICE
- Main branch: `main`.
- Project context began on **Saturday, 12 December 2026, approximately 19:20 WIB (07:20 PM)**. The user's opening request was: “oke kita update arsitektur nya kalo gitu dan merombak total prototype kemarin. karna ini firmware baru. kita buat repo baru di github dengan nama Fleet Device 2.0, Enrolment device 1.0, dan Fleet Management Dashboard 1.0.”
- The user then supplied a schematic diagram identified in the discussion as **Fleet Device Rev 1.2**, four pages. The architecture was intentionally reworked rather than continuing the previous prototype firmware.
- Three distinct products/repos were planned:
  1. **Fleet Device 2.0** — vehicle-side embedded controller.
  2. **Enrolment Device 1.0** — computer-connected biometric enrollment terminal; this is the first product the user chose to develop.
  3. **Fleet Management Dashboard 1.0** — central management/dashboard application.
- The enrollment terminal is not the fleet controller. Its immediate purpose is to capture/enroll a fingerprint and communicate with the dashboard over USB Web Serial. Fleet devices later receive authorized biometric data and can operate offline.
- User prefers incremental, test-driven development, separate test phases, precise repo/file changes, practical Windows/VS Code/PlatformIO instructions, and Indonesian responses. Do not skip hardware test gates or claim unverified results.

## 2. Original schematic — Fleet Device Rev 1.2 (four-page review notes)

The user supplied a four-page schematic at project kickoff. The following is the recorded review summary; treat it as a schematic-review interpretation, not as a replacement for re-opening the original drawing when exact electrical details are needed.

- **Page 1 — overall system/components:** LilyGO ESP32-S3 board, RTC, R503 fingerprint sensor, TFT display, keypad, battery, DC/DC converter and relay.
- **Page 2 — MCU/peripheral wiring:** R503 UART, TFT 8-pin interface, DS3231SN RTC, buzzer and keypad. The reviewed R503 UART setting was 57600 baud, with ESP32-S3 RX on IO11 and TX on IO12 in that Fleet Device schematic. This is distinct from the Enrolment Device ESP32-C3 pinout below.
- **Page 3 — power:** 18650 cell, BMS, latching power button, MC34063A-based boost supply for relay coil, and vehicle sensing/power rails.
- **Page 4 — vehicle sensing/interlock:** PC817 optocoupler ignition/bypass sensing, starter-interlock relay, and physical emergency bypass. The reviewed drawing was interpreted as the emergency bypass being a physical path parallel to the relay contacts; verify exact wiring from the original schematic before implementation.
- GPS, IMU and battery measurement were not clearly present in the reviewed schematic pages at that time; they were later explicit architecture additions.
- Exact connector pin numbering, rail voltages, protection, and pin mapping must be checked against the original schematic and actual modules before hardware fabrication. Do not infer wiring from wire colors.

## 3. Locked Fleet Device 2.0 architecture decisions

These are explicit user decisions, not suggestions:

1. Enrollment computer connection: **Web Serial**.
2. Offline authorization: **unlimited** (offline authorization is not time-limited by a fixed offline grace period).
3. Biometric storage: **both central/server and device-side**. Device-side storage includes encrypted ESP32 flash/cache and the fingerprint sensor; central database remains authoritative for management.
4. Mechanic identity: separate identity/profile from operator, while mechanics may also have operator-capable access when valid SIM/assignment permits (multi-role).
5. Emergency bypass: **physical**, not a software-only bypass.
6. Hardware compatibility: use **build profiles** for supported hardware configurations.
7. GNSS: **modem-based GPS/GNSS**.
8. IMU: **BNO085**.
9. Mechanic access: both mechanic and operator capabilities according to assigned role/authorization.
10. Hours meter: based on **ignition state**.
11. Central enrollment/database workflow: dashboard starts and controls enrollment; Enrolment Device communicates with the computer/dashboard via Web Serial; central records are assigned to fleet devices; fleet devices retain offline enrollment/authorization data.
12. SIM validity: expired SIM automatically removes access/authorization, but fingerprint template is retained. A supervisor can reactivate access; do not delete the biometric template solely because SIM validity expires.
13. Biometric transfer between central system and fleet device should be authenticated and secure; do not use MQTT as an unauthenticated biometric-template transport. Prior architecture discussion identified authenticated HTTPS for template transfer.
14. Offline unlimited authorization has an accepted limitation: a revocation made centrally cannot be guaranteed to reach a disconnected fleet device until it reconnects.
15. Dashboard/fleet scope discussed: operator/mechanic management, device assignment, telemetry, tasks, maps, maintenance, setup/Admin Mode and SIM validity handling.


## 3A. Original user-provided Fleet Device 2.0 product concept (preserve as requirements)

This section records the user's detailed concept supplied on 14 December 2026. It supplements, and does not replace, the locked decisions in Section 3. Where the original concept is incomplete, do not fill gaps by pretending the user specified them.

### Central enrollment, authorization and data flow

1. Enrollment records are managed in a **centralized server database**.
2. The Enrolment Device is connected to a computer over USB. The dashboard provides a **Start Enrollment** action, opens the operator/mechanic identity form, and coordinates fingerprint capture. Required identity data includes at minimum the person's **name** and the vehicle SIM's **validity/expiry date**.
3. Enrollment data is saved to the server database and can be accessed through the server/dashboard.
4. Fleet Management Dashboard can access enrollment records and **assign** an enrollment identity to the relevant Fleet Device/unit. Assignment/authorization controls whether that person may start/operate that unit.
5. Assigned enrollment/authorization data is transferred to the Fleet Device and retained in ESP32-S3 memory for offline access. This is consistent with the separate decision that biometric records are held centrally and device-side, with secure authenticated transfer and encrypted device storage.
6. When access is granted and during operation, Fleet Device reports telemetry/events to the server. Explicitly requested fields:
   - ignition state;
   - active operator identity;
   - operator/access session;
   - time access was granted;
   - device online/offline state and last-seen time;
   - cellular signal condition/strength;
   - GPS latitude and longitude;
   - estimated vehicle speed derived from GNSS movement.
7. SIM validity expiry automatically suspends the operator's access while retaining the fingerprint template. A supervisor can reactivate the retained identity/access. The expiry policy must not erase biometric data.
8. Offline access is unlimited as decided above. Because a disconnected device cannot receive central changes, revocations/expiry/reactivation updates made centrally may not take effect on that device until it reconnects; this limitation must be visible in the system's security model and operational UI.

### Fleet Device hardware compatibility

Fleet Device target hardware stated by the user:
- **LILYGO T-SIM7670G S3 Standard** or **LILYGO T-A7670G S3 Standard**.
- Fingerprint sensor: **GROW R503**.
- Other modules should carry forward from the earlier prototype/schematic as applicable, including RTC; confirm exact components and electrical interfaces against the schematic and actual board revision.
- TFT options: **ILI9341** or **ST7789V**, 2.8-inch class as discussed, with **landscape orientation**.
- Firmware must support both LilyGO modem-board variants and both TFT controller variants. Implement these as explicit build/hardware profiles; do not assume the two modem boards have identical pin mappings, modem APIs, power behavior, or display wiring. Compile/test each supported profile independently.
- Physical emergency button must be able to bypass the relay/interlock path and also report an emergency condition/event to the dashboard. Preserve the separate physical-bypass architecture decision; software reporting must not be the only bypass mechanism.
- Previously agreed additions remain: modem-based GNSS, BNO085 IMU, ignition-based hours meter, RTC, and the existing prototype peripherals where compatible.

### Fleet Device UI and behavior requirements

**A. Homepage**
- Show fingerprint icon and prompt asking the user to place a finger, unit name, ignition state, date/time, and hours meter.
- A square Setup button with gear icon is at the lower-left. Setup is available only from the homepage; do not place Setup access on other pages unless the user later changes this requirement.
- After successful operator authentication, replace the fingerprint prompt/icon area with operator identity and SIM validity/expiry information.
- Show a TASK button at lower-right after authentication. Its height should match the Setup button. Selecting it opens the TASK page.

**B. Access-denied and expired-license states**
- If the fingerprint is not enrolled/assigned to that unit, show an **Access Denied** page.
- If the fingerprint belongs to an operator whose SIM validity has expired, show a distinct **License Expired** page, including operator name, a message to contact the supervisor to request access, and an **ACCEPT** button that returns to Homepage.

**C. TASK page**
- Show operator name and the task checklist.
- Operator can mark tasks complete using the device navigation buttons.
- Dashboard sends each Fleet Device its task list. Each task record needs at minimum a task name and task coordinates.
- Include a Map button that opens the MAP page.**D. MAP page**
- Show task location point(s) and current Fleet Device location.
- Show angle/bearing relative to azimuth, compass/cardinal direction, and distance from Fleet Device to the selected task.
- Minimal point map is acceptable. OpenStreetMap basemap is a desirable/conditional enhancement (“if possible”), not a hard dependency for the first implementation.
- Heading/azimuth and distance should be derived from current GNSS/IMU data with clear handling for unavailable/stale fixes; do not fabricate location values.

**E. Maintenance page**
- Dashboard can send a fault/maintenance condition to a Fleet Device.
- Display a danger icon, **OUT OF SERVICE**, fault type/description, and instruction to contact the supervisor for further action.
- If a fault is active, the assigned task is to move the unit to the workshop for repair.
- **Access authorization remains granted for the purpose of moving the unit to the workshop**; model this as a constrained maintenance/workshop movement authorization rather than accidentally revoking all ability to start the machine. Preserve normal safety interlocks and the physical emergency-bypass design.

**F. Setup page and submenus**
- **Information:** unit name, Fleet Device name, firmware version, LTE signal strength, Fleet Device coordinates (latitude/longitude), battery percentage, and real-time clock.
- **Theme:** select Light Mode or Dark Mode.
- **Admin Mode:** enable administrator mode, start the ESP32-S3 Wi-Fi access point (SSID), and display a QR code for the device IP. A phone connected to that AP can open a local HTML configuration page.
- Local web configuration fields: Fleet Device name, MQTT endpoint, APN, and data roaming setting.
- Default APN should be populated for **Telkomsel** and data roaming should be **enabled by default**, because the user uses JavaMifi SIM cards and stated this is required by that provider. Keep these defaults editable in Admin Mode; do not hard-code them so they cannot be changed.
- The user described the phone joining the ESP32-S3 SSID and opening the shown IP. Do not assume captive-portal behavior unless separately implemented and tested.

### Additional telemetry candidates (proposals, not yet user-approved requirements)

The following are useful candidates to consider in the telemetry schema, but must remain labeled as proposed until the user approves them: device/unit identifier, firmware and hardware profile, event ID/sequence number, server-receive timestamp versus device-local event timestamp, GNSS fix validity/age/accuracy, heading, IMU tilt/roll/pitch, battery voltage/state, modem/APN/roaming status, RSSI/CSQ/RSRP/RSRQ where supported, hours-meter total, task progress/checklist state, maintenance state/fault code, emergency-button activation, authorization decision/reason, and connectivity/retry diagnostics. Avoid duplicating or conflating signal metrics that differ by modem technology.

### Incomplete item in the original message

The user's original text ended with the unfinished line **“7. fleet device memiliki”** and did not include the rest of that point. Treat it as an incomplete requirement; do not invent its intended continuation. Ask only if that missing point becomes necessary to a design decision.

## 4. Enrolment Device 1.0 — hardware baseline

### Confirmed/selected hardware
- MCU board: **ESP32-C3 SuperMini, 16-pin variant**. PlatformIO board target currently set to `esp32-c3-devkitm-1` as a provisional target; verify exact clone/board revision.
- Display: monochrome OLED **0.96 inch, 128×64, I2C**, SSD1306 assumed by current code; actual controller and address should be verified.
- Fingerprint sensor: **GROW R503**, with **WAKEUP enabled**.
- USB-C connection to computer, using ESP32-C3 native USB CDC serial.
- Firmware development environment: **VS Code + PlatformIO**, Arduino framework.
- Standard R503 3.3 V variant is the baseline. Do not assume it is the R503-5V variant. Verify exact sensor label, pin numbering and power requirements. Never determine connector pinout from wire color.

### Current pin map in repo `include/pin_config.h`
| ESP32-C3 | Connected device | Meaning |
|---|---|---|
| GPIO0 | OLED SDA | I2C data |
| GPIO1 | OLED SCL | I2C clock |
| GPIO4 | R503 TXD | MCU UART RX |
| GPIO5 | R503 RXD | MCU UART TX |
| GPIO6 | R503 WAKEUP | Active-low touch/wakeup input |
| 3V3 | OLED VCC, R503 supply pins per confirmed sensor pinout | 3.3 V rail |
| GND | OLED/R503/common ground | Common ground |
| USB-C | Computer | Native USB CDC serial |

- OLED I2C address configured as `0x3C` (verify actual module).
- R503 UART configured as 57600 baud.
- USB serial configured as 115200 baud.
- GPIO18/19 are native USB-related pins; avoid repurposing them. Avoid ESP32-C3 strapping/onboard LED pins GPIO8/9/2 unless exact board design is verified.
- Keep interrupt handlers minimal: set a flag only; handle sensor/serial/display work in the main loop.
- Ensure adequate 3.3 V regulator capacity and local sensor decoupling.

## 5. Enrolment Device user experience requirements

Before enrollment starts:
- OLED shows a random idle character animation inspired by Daiso Mochi-like characters. User will supply bitmap assets as `.h` files later.
- Touch/finger activity detected by R503 WAKEUP triggers a love/happy animation.
- Repeated touches within a short interval trigger an angry animation.
- If there is no touch/finger activity and no command for **10 minutes**, turn off the OLED display. MCU, R503 and USB serial remain active.
- Touch or a host command should wake the display.
- During enrollment, on-screen prompts must track the dashboard/host workflow: place finger, lift/remove, place the same finger again, complete/success or failure.
- Random idle/love/angry animations are **not yet implemented**; do not represent them as complete.
- P0 used a **2-minute test-only sleep timeout** to speed up testing. P5 also uses a separate 2-minute test-only constant in `src/tests/P5/main.cpp`; shared `include/pin_config.h` design baseline remains 10 minutes.

## 6. Repository and development workflow

Repository: `endyarfian/ENROLLMENT-DEVICE`
- Local Windows path: `D:\DIY PROJECT\A.T.O.M\Enrolment Device\ENROLLMENT-DEVICE`
- Main branch: `main`.
- PlatformIO config: `platformio.ini`.
- PlatformIO board target: `esp32-c3-devkitm-1`; framework Arduino; monitor 115200; upload speed 460800; USB CDC build flags:
  - `-D ARDUINO_USB_MODE=1`
  - `-D ARDUINO_USB_CDC_ON_BOOT=1`
- Dependencies include Adafruit GFX, Adafruit SSD1306, Adafruit BusIO, Adafruit Fingerprint Sensor Library.
- Separate PlatformIO environments `p0` through `p5`, each filters source to its own `src/tests/Px/` directory:
  - `pio run -e p0` ... `pio run -e p5`
  - upload e.g. `pio run -e p2 -t upload`
  - serial monitor: `pio device monitor -b 115200`
- User works in Windows PowerShell/VS Code. PlatformIO CLI was initially not recognized but was subsequently set up and working.
- Serial monitor recently used COM7. A transient `Disconnected (ClearCommError failed ...)` followed by reconnect was observed; monitor reconnected.
- If startup logs are missed, reconnecting Serial Monitor after boot may omit setup messages. Latest P2 firmware waits up to 8 seconds for native USB CDC before printing boot diagnostics.
- Always fetch the current GitHub file/blob SHA before updating an existing file. Do not overwrite a newer user change using an old SHA.
- Do not claim local build/upload passed unless user supplies the PlatformIO output or a tool actually runs the build. Hardware pass claims must be grounded in user-supplied logs.

## 7. P0–P5 test-stage scope

| Stage | Scope | Persistent sensor write? |
|---|---|---|
| P0 | OLED initialization, R503 UART handshake, WAKEUP event, OLED inactivity sleep/wake, USB serial/status | No |
| P1 | Read-only fingerprint image capture and temporary feature conversion | No |
| P2 | Local enrollment into a test slot; create/store one fingerprint template | Yes, one template |
| P3 | Fingerprint search/verification against stored template | No |
| P4 | USB serial protocol smoke test (PING/INFO/COUNT/CAPTURE, parser handling) | No |
| P5 | Host-command enrollment-flow simulation and display/status prompts; not production dashboard integration | No |
Test plans are under `tests/P0` ... `tests/P5`; consolidated results in `tests/TEST_REPORT_TEMPLATE.md`.
### P0 — confirmed PASS
- OLED initialization: PASS.
- R503 UART handshake: PASS.
- WAKEUP touch detection: PASS after debugging.
- OLED sleep at 2-minute P0 test timeout: PASS.
- Touch wakes OLED: PASS.
- USB serial remained responsive and uptime advanced without observed reset in supplied excerpt.
- User reported three successful sleep/wake cycles and explicitly accepted P0 as PASS.
- Supplied log uptime advanced from approximately 575117 ms to 635122 ms.
- R503 onboard LED diagnostic behavior was not tested.
- P0 code commit previously recorded: `c683977e5872bb236cdfee8332fb1216866e1a54`; P0 test plan commit: `f822ad5dccd1105a27f06d2c1b91c779805bf75c`.

### P1 — confirmed PASS (with test coverage limits)
- Read-only capture and `image2Tz(1)` feature conversion.
- Three successful same-finger capture/conversion operations.
- Template count stayed 0 before and after; no persistent template write.
- Two early `IMAGE_CAPTURE: FAIL code=2` results occurred because no finger was detected at immediate capture time (FINGERPRINT_NOFINGER).
- One `ERROR: unknown_command` appeared from extraneous serial input and did not affect successful captures.
- Different-finger capture was not tested/recorded.
- P1 current behavior at that time called `getImage()` immediately; it did not wait for a finger, so user had to place/hold finger before entering CAPTURE. A future improvement may wait up to 10 seconds for finger presence.

### P2 — confirmed FULL PASS (latest result)
Hardware: ESP32-C3 SuperMini + R503; Serial 115200; R503 UART 57600.
Boot diagnostics:
```
P2 LOCAL ENROLLMENT TEST
R503: OK
PARAMETERS: OK status=0x0004 system_id=0x0000 capacity=200 security=3 packet_len=128 baud=57600
TEMPLATE_COUNT: 0
Commands: HELP | INFO | COUNT | ENROLL <slot>
Safety: enrollment is allowed only when TEMPLATE_COUNT is 0.
This test does not delete templates.
```
Enrollment log:
```
TEMPLATE_COUNT: 0
DATABASE_EMPTY: confirmed; target_slot=1
WARNING: this test writes ONE new template to the requested slot.
P2: Place finger (1/2)
CONVERT_1: OK
Lift finger completely...
P2: Place SAME finger again (2/2)
CONVERT_2: OK
CREATE_MODEL: OK
P2_RESULT: PASS stored_slot=1
TEMPLATE_COUNT: 1
```
After fully powering off and on again, boot and COUNT both reported `TEMPLATE_COUNT: 1`. Thus the template persisted across a power cycle.
- P2 final result: **PASS FULL** for local enrollment and persistence.
- Slot 1 is now occupied by the test fingerprint and MUST NOT be enrolled over or deleted during P3.
- Sensor reports capacity 200, security 3, packet length 128, baud 57600, status 0x0004, system_id 0x0000.
- Build/upload logs were not supplied as separate evidence; report them as NOT RECORDED, not PASS.
- Important debugging history: previous P2 code called `loadModel(slot)` to infer whether a slot was empty. Sensor returned code 12 (`FINGERPRINT_DBRANGEFAIL`) and code aborted before writing. Do not treat code 12 as proof that slot is empty or occupied. The revised safe test uses total `TEMPLATE_COUNT == 0` as a conservative whole-database-empty condition. It is not a per-slot occupancy map and should not be generalized to a nonempty production database. Do not run `ENROLL 1` again.
- P2 code fix commit previously reported: `3d1a940d1af4e5c017cb1a6dd3c3353c0a80f17b` (verify branch head if referencing later).

## 8. Current next step: P3

- P3 is now **FULL PASS** using the existing template at **slot 1**.
- The first implementation used `fingerFastSearch()` (High Speed Search instruction 0x1B), which returned `SEARCH_FAIL: 252` (0xFC) on this R503. The firmware was corrected to use the standard Search instruction through `fingerSearch(1)` (instruction 0x04).
- Corrected P3 prints `SEARCH_METHOD: STANDARD (0x04)`.
- Registered finger: **6 successful matches out of 6 attempts**, all returned slot 1. Observed confidence values: 294, 59, 224, 238, 252, 66 (raw sensor values, not percentages).
- Unregistered finger: **1 test returned NOT_FOUND**, as expected.
- Template count remained exactly 1 before and after every verification. P3 performed no enrollment, deletion, overwrite, or persistent database modification.
- One `ERROR: unknown_command` appeared between successful attempts; subsequent verification continued normally and template count remained 1. Treat as extraneous serial input/parser noise, not a biometric failure.
- User supplied successful build/upload output for P3 and the successful serial logs. P3 final result: **PASS FULL**.
- Preserve slot 1; do not run P2 enrollment or any delete operation.


## 9. Current state summary and strict cautions

- P0: PASS.
- P1: PASS (different-finger test not recorded).
- P2: PASS FULL (one template stored in slot 1 and survives power cycle).
- P3: PASS FULL (6/6 registered-finger matches, 1/1 unregistered-finger rejection, template count remained 1; read-only).
- P4: PASS with USB CDC reconnect/boot-log visibility caveat (see Section 10).
- P5: PASS for tested host-command prompt simulation, R503 touch, 2-minute test-only OLED sleep/wake, USB command responsiveness, and template preservation; see Section 10.
- Template slot 1 is occupied and reserved for P3.
- No template deletion has been performed; no deletion function should be introduced casually.
- P2 enrollment writes persistent biometric data. Warn before any write and require a confirmed empty slot/database.
- A global template count of zero only proves database empty; when count > 0, a per-slot map/verified occupancy mechanism is needed before selecting another slot. Never rely on `loadModel()` error code 12 as an empty-slot test.
- Do not mix Fleet Device ESP32-S3 pin assignments (e.g. schematic IO11/IO12 for R503) with Enrolment Device ESP32-C3 GPIO4/GPIO5.
- The original four-page schematic is a separate Fleet Device Rev 1.2 design; the Enrolment Device is a newly defined ESP32-C3/OLED/R503 USB terminal.
- For future continuation, first inspect current repo state/files before editing; preserve the user's main-branch workflow unless they request a branch.

## 10. P4 and P5 — latest hardware test results (14 December 2026)

### P4 — Serial protocol smoke test
- Hardware functions observed passing: USB CDC boot, R503 UART ready, PING/PONG, INFO, COUNT, CAPTURE with temporary feature conversion, unknown-command response, repeated PING, and long-line overflow response (`ENROLL/1 ERROR line_too_long`).
- Template count remained 1 after CAPTURE and parser robustness tests.
- USB disconnect/reconnect produced a transient Windows/PlatformIO `ClearCommError` and the boot banner was not consistently visible after reconnect/reset. However, the serial command channel remained functional: INFO reported `r503=ready`, COUNT returned 1, and PING returned PONG. Record USB reconnect as functional command-channel recovery with a boot-log visibility caveat, not as proof that boot diagnostics were captured on every reconnect.
- P4 hardware result: PASS for tested protocol functions, with USB CDC reconnect/boot-log caveat.
- Build/upload: not separately recorded in the supplied conversation evidence.

### P5 — Enrollment UI / host-command simulation
- P5 is a serial-terminal/dashboard simulation, not real browser Web Serial or server integration.
- User confirmed dashboard-simulator commands and OLED prompts behaved as intended:
  - `ENROLL/1 START_ENROLLMENT`: enrollment start / follow dashboard.  - `ENROLL/1 PROMPT PLACE_FINGER`: display asks user to place finger.
  - `ENROLL/1 PROMPT PLACE_AGAIN`: display asks user to lift and place the same finger again.
  - `ENROLL/1 PROMPT SUCCESS`: display reports enrollment success.  - `ENROLL/1 PROMPT FAILED`: display reports failure / try again.
  - `ENROLL/1 END_ENROLLMENT`: display returns to ready / waiting for dashboard.
- Boot diagnostics: USB_SERIAL READY, OLED OK, R503 OK, P5 READY.
- R503 touch: PASS; serial event `ENROLL/1 EVENT touch_detected`, OLED showed `Finger detected`.
- P5 test-only OLED sleep timeout: 2 minutes (local constant in `src/tests/P5/main.cpp`). Shared production baseline in `include/pin_config.h` remains 10 minutes.
- OLED sleep and wake: PASS; observed `display_sleep`, then `display_wake` and `touch_detected`.
- After sleep/wake, COUNT responded with `ENROLL/1 COUNT value=1`; USB remained responsive and template database unchanged.
- P5 hardware result: PASS for the tested simulation flow, touch detection, sleep/wake, USB responsiveness, and template preservation.
- Build/upload: not separately recorded as distinct PlatformIO output.
- Not included in P5 PASS: actual dashboard Web Serial integration, server communication, biometric transfer/encryption, random idle character animation, and love/angry animation assets.


---

## 11. Current repository state addendum — 14 December 2026

This addendum supersedes earlier Enrolment Device status notes where they describe P0–P5 as the latest active firmware or describe the fingerprint database as containing only one template.

### Active firmware and PlatformIO

- Active firmware source: `src/protocol/` (P6).
- Active PlatformIO environment: `p6`.
- Repository `platformio.ini` now sets `default_envs = p6`. Historical environments `p0` through `p5` remain available and retain their source filters.
- The device reports firmware identity `1.0.0-dev`; this is not a production release.
- Use `pio run -e p6` explicitly when building the active firmware.

### Latest verified sensor state

After P6.5-D enrollment preparation/capture/cancel and P6.5-E USB reconnect, the user supplied read-only verification:
- Template count: 2.
- Slot 1: occupied.
- Slot 2: occupied.
- Slot 3: empty.
- Next available slot: 3.

Do not use ENROLL_COMMIT, deleteModel(), emptyDatabase(), or any database-clear operation without explicit authorization. P6.5-D did not send ENROLL_COMMIT.

### P6.5 host integration results

- A — Web Serial connection and HELLO handshake: FULL PASS.
- B — PING, INFO, STATUS, CAPABILITIES, template count, slot inspection, next-slot discovery: FULL PASS.
- C — DEVICE_READY, FINGER_DETECTED, FINGER_REMOVED: FULL PASS, with repeated finger-presence cycles.
- D — ENROLL_PREPARE, CAPTURE_FIRST, CAPTURE_SECOND, ENROLL_CANCEL: FULL PASS. Both captures reported persistent=false; cancel returned cancelled=true.
- E — USB disconnect/reconnect, HELLO, DEVICE_READY, PING, GET_INFO: FULL PASS.
- Final template integrity verification confirmed count 2, slots 1 and 2 occupied, slot 3 empty, next slot 3.
- Initial ESP32-C3 ROM boot text may appear as INVALID JSON in the browser log. The subsequent valid HELLO response is the protocol handshake; ROM text is not a JSON Lines message.

### Repository cleanup progress

- README refreshed to describe P6 as the active firmware and P0–P5 as retained historical test environments.
- Added hardware baseline, development workflow, project status, and test history documents under `docs/`.
- Added P6.5 host integration test procedure under `tests/protocol/P6.5-host-integration/`.
- Updated test-suite indexes and protocol test documentation.
- Added `.gitignore` for PlatformIO build output and local temporary artifacts.
- Changed PlatformIO default environment from `p0` to `p6`; explicit historical environments remain available.
- Host Test Client explanatory text clarified to distinguish read-only query buttons from the separate non-persistent enrollment workflow.
- No firmware source behavior was changed as part of this documentation/configuration cleanup.
- Build verification after the PlatformIO default change is still pending; do not treat this cleanup as build-verified until the user runs the build or a build tool reports success.

### Next repository cleanup actions

1. Review and reconcile the older handoff notes in this file against the current P6 state; preserve useful P0–P5 history.
2. Audit root-level `src/main.cpp` and all PlatformIO source filters before deciding whether it is obsolete or should be retained as an explicitly documented legacy entry point.
3. Review test-report template and test-plan consistency.
4. Run local P6 build and historical environment build checks where needed.
5. Only after verification, begin P7 source stabilization.


## 12. P8 — Data Communication (decision recorded 14 December 2026)

**Status:** Defined and documented; implementation has not started. Repository: https://github.com/endyarfian/ENROLLMENT-DEVICE. Branch: `main`.

### User-approved objective
Export a fingerprint template from the Enrollment Device's GROW R503, transfer it from ESP32-C3 to a React Front-End over USB, send it through a local backend API, store it in PostgreSQL running under Laragon, retrieve it, and verify byte integrity. End-to-end target: `R503 → ESP32-C3 export → USB CDC / JSON Lines → React (Vite + TypeScript) → local Node.js + TypeScript REST API → PostgreSQL (Laragon) → retrieve/checksum`.

### Architecture decisions
1. All Enrollment Device and planned Fleet Device biometric sensors use GROW R503.
2. React Front-End controls enrollment/export and submits data to the backend.
3. Firmware communicates over USB CDC; it does not connect directly to PostgreSQL, Supabase, or internet.
4. React must not connect directly to PostgreSQL. Use a local Node.js + TypeScript REST API.
5. Laragon PostgreSQL is the temporary development database.
6. Local USB operation does not require backend registration. `device_id: null` is valid for HELLO/enrollment/export. Optional inventory registration is separate.
7. Supabase production, Tauri, SQLite offline cache, Vercel, MQTT, Fleet Device import, whitelist assignment, and vehicle testing are outside P8.
8. Fleet Device hardware is not available and is not a P8 dependency.

### P8 breakdown
- P8.1 — R503 Template Export Feasibility: inspect exact pinned Adafruit Fingerprint library and current firmware; establish actual read-only export API/sequence, byte length, framing, transfer limits, timeout, checksum, and hardware proof. No firmware change/upload in this audit.
- P8.2 — Firmware Template Export: implement a dedicated read-only, session-protected, bounded transfer command only after P8.1 establishes feasibility.
- P8.3 — React Front-End: Vite + React + TypeScript; Web Serial handshake, export, chunk reassembly, integrity validation, operator metadata.
- P8.4 — Local API + PostgreSQL: Node.js + TypeScript API; store template bytes as PostgreSQL BYTEA with metadata and audit.
- P8.5 — End-to-End Test: export → USB → React → API → PostgreSQL → retrieve → byte/length/SHA-256 verification.

### Safety and baseline
- Latest confirmed R503 state before P8: count 2; slot 1 occupied; slot 2 occupied; slot 3 empty; next available slot 3. Preserve slots 1 and 2.
- P8.1 must be read-only. Do not execute `ENROLL_COMMIT`, `storeModel`, overwrite, delete, `deleteModel()`, or `emptyDatabase()` during export feasibility.
- Slot count/info is not template export. Export is proven only after actual template bytes are received and integrity-checked.
- No changed firmware upload without explicit user authorization.- Treat template data as sensitive biometric data; do not expose raw bytes in normal list responses/browser logs. Production encryption, key management, authorization, retention, and audit policy must be designed before Supabase deployment.
- Verify actual template format/length and library behavior; same sensor model alone does not prove byte-level compatibility.
- P6 remains validated baseline; P7.7 passed for executed scope; `default_envs = p6`; firmware `1.0.0-dev`; `device_id: null`.
### Documentation and next action
- `tests/P8-Data-Communication/README.md`
- `tests/P8-Data-Communication/P8.1-template-export-feasibility/README.md`
- `docs/project-status.md`, root `README.md`, and this `memory.md` were updated.
- Next: perform P8.1 source/library audit. Separate source evidence from hardware-confirmed behavior. Do not implement firmware until the export method and transfer framing are justified.


## 12A. P8.1 initial source-audit findings — 14 December 2026

- PlatformIO pins `adafruit/Adafruit Fingerprint Sensor Library@2.1.4`.
- Inspected upstream source at tag `2.1.4`: `Adafruit_Fingerprint::loadModel(uint16_t location)` sends LOAD for the selected slot into character buffer 1; `getModel()` sends UPLOAD for buffer 1 and the sensor streams template bytes over UART.
- Official `examples/show_fingerprint_templates/show_fingerprint_templates.ino` at tag 2.1.4 documents two data packets, 267 bytes each, 256 payload bytes per packet, 11 framing/checksum bytes per packet, 534 raw bytes total, and 512 template payload bytes total.
- The standard `Adafruit_Fingerprint_Packet` buffer is only 64 bytes; the official extractor reads the template stream directly from UART. P8 firmware therefore needs a dedicated bounded receiver/parser, not `getStructuredPacket()` for the full template stream.
- The official example is not production-grade transfer code: it reads fixed byte counts/offsets and does not validate packet headers/checksums. P8 should implement strict packet parsing, checksum validation, timeout/partial-transfer handling, and bounded USB framing.
- Source-level conclusion: feasible with custom receiver/parser. Hardware behavior on this project's R503 remains unverified; P8.1 is still open. No firmware source change, upload, or persistent sensor operation was performed.
- Audit report: `tests/P8-Data-Communication/P8.1-template-export-feasibility/AUDIT-REPORT.md`.


## 12B. P8.2 initial firmware implementation — 14 December 2026

- Added isolated source files: `src/data-communication/p8_main.cpp`, `protocol_handler.cpp/.h`, and `template_export_service.cpp/.h`.
- Added `[env:p8]` in `platformio.ini`; `default_envs = p6` remains unchanged. P8 environment reuses P7 stabilization modules but excludes P7's `p7_main.cpp` and `protocol_handler.cpp`, and compiles the P8 entry/handler/service instead. P7 and P6 source files are not modified by this implementation.
- Added read-only command `EXPORT_TEMPLATE` with `{slot}` request data. It calls `finger.loadModel(slot)` then `finger.getModel()`, receives two 256-byte payload packets (expected first DATA 0x02, second END_DATA 0x08), validates EF01 header, address consistency, packet length 258, and sensor packet checksum, then returns a single JSON response containing Base64 data, length 512, format marker, and CRC32. It rejects invalid slot/session/sensor/transfer errors.
- This is an initial source implementation only. No PlatformIO build, firmware upload, or hardware export test has been performed. Packet type/order, 512-byte length, and response-size behavior must be confirmed by build and hardware tests. Do not claim the firmware works yet.
- Next action: user pulls latest `main` and runs `pio run -e p8`; inspect compile output before considering any upload. Upload requires explicit user authorization. Preserve R503 slots 1 and 2.


## 12C. P8 build result — 14 December 2026

- User ran `pio run -e p8` locally.
- Output: `Successfully created ESP32-C3 image`; environment p8 SUCCESS; 1 succeeded; duration 92.69 seconds.
- Treat as user-reported successful compile/image generation only. It does not prove firmware upload or actual R503 template export. Hardware verification is still pending.
- Next gate: request explicit authorization before uploading P8 to the ESP32-C3; then perform read-only export validation while preserving fingerprint slots 1 and 2.


## 12D. P8 first hardware export result and P8.3 diagnostics — 15 December 2026

- User-reported P8 hardware test on COM7: USB connection, HELLO/DEVICE_READY, PING, GET_INFO, GET_STATUS, GET_CAPABILITIES all passed.
- Read-only integrity before export: template_count=2; slot1 occupied; slot2 occupied; slot3 empty.
- `EXPORT_TEMPLATE` for slot1 and slot2 both returned `TEMPLATE_TRANSFER_INVALID`. Follow-up integrity check remained count=2, slots1/2 occupied. No evidence of template database mutation.
- Compared P8 receiver against pinned Adafruit Fingerprint library 2.1.4 source and official `show_fingerprint_templates` example. Library's example documents 534 raw UART bytes and 512 payload bytes in two 267-byte packets. Source sequence is `loadModel(slot)` then `getModel()`; this is read-only with respect to persistent template DB.
- Updated `src/data-communication/template_export_service.cpp` for P8.3 diagnostics. Failure responses now include `failure_stage`, `packet_index`, `packet_type`, `packet_length`, `header_bytes_scanned`, `body_bytes_received`, and checksum values when available. Parser searches for EF01 within a bounded 64-byte noise window. Raw biometric payload is never logged or returned on failure.
- Diagnostic failure classifications: HEADER_TIMEOUT, PACKET_LENGTH, PACKET_TYPE, ADDRESS_MISMATCH, BODY_TIMEOUT, CHECKSUM_MISMATCH. These are possible classifications only; actual failure cause awaits hardware result.
- Commit for diagnostic firmware source: 439fa2608b21649113574fdadf2967e372f88acf.
- Docs updated in P8 README and docs/project-status. P8 diagnostic source is not yet build-verified or hardware-tested. Need user to pull and run `pio run -e p8`; inspect build before asking for upload authorization. Existing upload authorization was for previous P8 image; do not assume it automatically authorizes uploading this changed diagnostic image.
- Preserve slots 1 and 2. No persistent fingerprint operations; `ENROLL_COMMIT`, `storeModel`, delete, and empty commands remain prohibited during diagnostics.


## 12E. P8 packet-size diagnosis and variable packet parser — 15 December 2026

- User supplied P8.3 hardware diagnostics: EXPORT_TEMPLATE slot1 returned `PACKET_LENGTH`, packet_index=1, packet_type=2 (DATA), packet_length=130, header_bytes_scanned=2, body_bytes_received=0. Same result repeated for slot1 and slot2. GET_TEMPLATE_COUNT=2; next slot=3; slot1/2 occupied and slot3 empty. This identifies a valid-looking DATA header with length field 130; parser's old hard-coded expectation of 258 was wrong for this sensor's packet size.
- R503 manual source says packet data size is determined by packet-length setting and is 128 bytes before delivery; data packet length field is N+2. Therefore length=130 corresponds to 128 payload bytes plus two checksum bytes. The manual also describes packet identifiers 0x02 for continuation and 0x08 for final packet. Source refs used: R503 manual search result `turn226458search28` / `turn226458search30`; Adafruit extractor example `turn226458search0` describes 512 payload bytes at 256-byte packet size, explaining why the example's 2-packet assumption did not match this device's 128-byte packet configuration.
- Updated `src/data-communication/template_export_service.cpp` to parse packet length dynamically (bounded 32–256 payload bytes), validate each packet checksum and sensor address, accumulate payload up to exactly 512 bytes, and stop only on END_DATA (0x08). It allows multiple DATA packets before the final END_DATA packet, with a bounded maximum of 16 packets. No biometric bytes are logged. Commit: f353d3deb5f899d17c1ab489042064372f50735a.
- This is a source-level correction based on hardware-observed packet_length=130 plus R503 manual. Build and hardware verification of this new parser are pending. Next: user pulls main and runs `pio run -e p8`. Do not upload this changed image without explicit authorization. Preserve templates; no persistent write/delete operations.


## 12F. P8 configuration-aware export receiver — 15 December 2026

- Audited the current `main` source and pinned upstream Adafruit Fingerprint Sensor Library 2.1.4. Confirmed `getParameters()` maps packet-size register values 0/1/2/3 to actual byte sizes 32/64/128/256 in `finger.packet_len`; it does not leave the field as the raw enum. The same header defines `device_addr` as a public parameter, but the receiver intentionally learns the stream address from packet one and validates consistency thereafter.
- Updated the P8 export path to call `finger.getParameters()` before `loadModel()`/`getModel()`, reject unsupported packet sizes, calculate expected packet count as 512 divided by payload size, enforce exact payload length for every packet, require DATA for all preceding packets and END_DATA for the final packet, validate every checksum, and validate a stable packet address. It does not call `setPacketSize()`; reading parameters is read-only.
- Firmware commit: `02453f30d77ea22fe1e083a37038c73f2d668327`.
- Updated Host Test Client to log `failure_stage`, packet index/type/length, header bytes scanned, and body bytes received when firmware returns an export error, without logging biometric bytes. Commit: `5168d1a147c3784ecdd2005e3c38bfc359370e87`.
- User-described mock parser results across 32/64/128/256-byte packet sizes are simulation-only evidence and are not independently reproduced in this session. Current source changes are committed; P8 build and hardware validation are still pending.
- Next: user pulls latest `main`, runs `pio run -e p8`, and shares the complete result. If build passes, request explicit authorization before uploading the changed firmware. Hardware test order: read-only baseline check; export slot 1; verify browser Base64 length=512 and CRC32; re-check template count and slots; only then export slot 2. Preserve slots 1 and 2; no ENROLL_COMMIT/store/delete/clear operations.


## 12G. P8 R503 template-size correction and chunked transfer — 15 December 2026

- Corrected an earlier P8 audit error: the GROW R503/R503-M22 User Manual v1.4 distinguishes **Characteristic value size = 512 bytes** from **Template size = 1536 bytes**. The prior P8 implementation incorrectly used 512 bytes as the full template length. Manual sources: https://robu-prod-media.s3.ap-south-1.amazonaws.com/uploads/2024/08/R503-fingerprint-module-user-manual.pdf (technical specifications page 6; UpChar page 23; UART packet sending/receiving process page 36).
- The manual describes UpChar (instruction 0x08), configurable packet payload sizes 32/64/128/256, DATA packet ID 0x02 for continuation, END_DATA 0x08 for the final packet, and a final packet that may be shorter. For 128-byte packets, 1536 bytes corresponds to 12 full payload packets if the last packet carries payload.
- User's P8 hardware log after the previous parser accumulated 512 bytes reported a fifth DATA packet with packet_length=130 (128-byte payload + 2-byte checksum). This is consistent with the 1536-byte specification; full 1536-byte reception is not yet hardware-proven.
- Revised P8 source committed on main:
  - `src/data-communication/template_export_service.cpp`: template payload 1536; bounded parser accepts packet sizes 32/64/128/256; waits for END_DATA; validates address, packet size, checksum; maximum 52 packets.
  - USB protocol: `EXPORT_TEMPLATE {slot}` returns transfer metadata only; `READ_TEMPLATE_CHUNK {transfer_id, chunk_index}` returns one 384-byte chunk Base64-encoded; `END_TEMPLATE_EXPORT {transfer_id}` clears cache.
  - Four 384-byte chunks keep JSON Lines responses under the 1024-byte bound.
  - Firmware RAM cache clears on END, 60-second inactivity timeout, new export, and USB session deactivation.
  - Host Test Client reassembles four chunks, validates metadata/length/CRC32, redacts chunk Base64 in logs, and zeroes its assembled buffer after validation.
- Relevant source commits: `8a209414` (1536-byte/chunked implementation), `d0240ff0` (capabilities), `ac0be953` (host chunk reassembly), `cb666622` (packet bound), `65b8a90a` and `735585a4` (cache cleanup on USB session loss), `dd884417` (clear cache before new export), `40ea932a` and `23d413ef` (host buffer/metadata cleanup). Docs corrected in `1a2cabfa`, `530d5c38`, `3131c9dd`, and `2e2e7321`.
- Latest source is committed, but user has not yet pulled, built, or uploaded this revision. Do not claim compile or hardware pass. Next: user runs `git pull --ff-only origin main` and `pio run -e p8`; inspect build output. If build succeeds, obtain explicit upload authorization. First hardware export test slot 1 only, then verify count=2, slots1/2 occupied, slot3 empty. No ENROLL_COMMIT/store/delete/empty operations.

## 12H. P8.2 hardware export and P8.3 host-transfer validation — 15 December 2026

**This addendum is the latest authoritative P8 status and supersedes earlier statements in 12A–12G and the original P8 next-action notes wherever they say the revised 1536-byte implementation is still awaiting hardware verification.** Earlier 512-byte parser results remain historical and superseded.

### P8.1 — R503 export feasibility: PASS for the tested hardware path

- The GROW R503/R503-M22 User Manual v1.4 distinguishes a 512-byte characteristic value from a 1536-byte fingerprint template.
- Read-only sensor sequence: `loadModel(slot)` followed by `getModel()` / UpChar. Packet size is read from sensor parameters; the tested device used 128-byte payloads.
- Hardware subsequently demonstrated successful reception and export of the complete 1536-byte template for both occupied slots.
- The earlier assumption that 512 bytes was the full template was incorrect and is superseded.

### P8.2 — Firmware Template Export: HARDWARE PASS for slots 1 and 2

The revised P8 firmware was exercised on the ESP32-C3 over COM7 at 115200 baud. User-supplied logs confirm:
- HELLO/DEVICE_READY, PING, GET_INFO, GET_STATUS and GET_CAPABILITIES passed.
- `EXPORT_TEMPLATE {slot}` returned metadata for slot 1 and slot 2 with `template_length=1536`, `sensor_packet_payload_size=128`, `sensor_packet_count=12`, `chunk_size=384`, `chunk_count=4`, `template_format=r503-template-1536-byte-v1`, `encoding=base64-per-chunk`, and `read_only=true`.- Both exports were served as four 384-byte chunks through `READ_TEMPLATE_CHUNK`, with offsets 0, 384, 768 and 1152.
- Both transfers ended successfully using `END_TEMPLATE_EXPORT`, returning `released=true`.
- The firmware path is read-only. No enrollment commit, template write, overwrite, or delete was invoked.

CRC32 values reported by firmware metadata and independently checked by the Host Test Client:- Slot 1: decimal 4260366084 = `0xFDF00704`.
- Slot 2: decimal 1449045656 = `0x565EAE98`.

The logs prove the device produced 1536-byte template exports and all four chunks for each slot. The separate PlatformIO build output for this exact final revision was not included in the supplied log; record hardware execution as confirmed, but do not invent a separate build-report result.

### P8.3 — Host Web Serial transfer harness: PASS

The current `tests/host-client/index.html` test harness successfully:
- Performed Web Serial connection and HELLO handshake.
- Validated export metadata.
- Requested all four chunks for each slot.
- Strictly decoded Base64 and reassembled exactly 1536 bytes per template.
- Verified CRC32 against the firmware metadata:
  - Slot 1: `0xFDF00704` — PASS.
  - Slot 2: `0x565EAE98` — PASS.
- Redacted Base64 biometric chunks from serial logs and zeroed the assembled browser buffer after validation.
- Released each firmware transfer cache successfully.

Important scope distinction: this is a successful **plain HTML/JavaScript Web Serial host-test harness**, not proof that the planned production React + Vite + TypeScript application has been implemented. The React application remains a separate task.

### Post-export fingerprint database integrity: PASS for checked fields

After both exports, user supplied read-only checks confirmed:
- `GET_TEMPLATE_COUNT`: 2.
- Slot 1: occupied.
- Slot 2: occupied.
- Slot 3: empty.
- `GET_CAPABILITIES` still reports fingerprint template read=true, write=false, delete=false.

The logs do not show a post-export `GET_NEXT_AVAILABLE_SLOT`; the pre-export result was slot 3. Do not claim that this particular query was repeated after export. No evidence indicates any persistent sensor database mutation.

### Detailed P8 work breakdown and current status

| Stage | Scope | Status |
|---|---|---|
| P8.1 | R503 template export feasibility, manual/library audit and read-only hardware path | PASS |
| P8.2 | ESP32-C3 firmware export, 1536-byte receive, bounded cache and chunked USB protocol | HARDWARE PASS for slots 1 and 2 |
| P8.3 | Host Web Serial harness, four-chunk reassembly and CRC32 validation | PASS for slots 1 and 2 |
| P8.4 | Production React + Vite + TypeScript front-end and operator metadata workflow | NOT STARTED / NOT VERIFIED |
| P8.5 | Local Node.js + TypeScript API and PostgreSQL BYTEA persistence/audit | NOT STARTED |
| P8.6 | Full React → API → PostgreSQL → retrieval and SHA-256 verification | NOT STARTED |

The earlier P8 plan grouped React as P8.3, API/database as P8.4 and E2E as P8.5. For execution tracking, P8.3 is now explicitly split: the existing plain Web Serial harness is the completed host-transfer proof; the production React front-end is tracked as P8.4, local API/PostgreSQL as P8.5, and full E2E as P8.6. This numbering clarification does not imply that React or backend work has been completed.

### Current safe baseline and next step

- R503 count remains 2 after exports; slots 1 and 2 are occupied; slot 3 is empty.
- Preserve slots 1 and 2. No `ENROLL_COMMIT`, `storeModel`, overwrite, delete, `deleteModel()`, or `emptyDatabase()` during remaining P8 work unless the user explicitly authorizes a separate enrollment test.
- No raw biometric payload was included in the supplied logs.
- Firmware export milestone P8.2 and host transfer harness milestone P8.3 are complete for the tested hardware/slots.
- Next development stage: implement the actual React + Vite + TypeScript front-end (P8.4), then local API/PostgreSQL (P8.5), followed by full persistence/retrieval integrity test (P8.6).
- Keep `default_envs = p6`; do not change the PlatformIO default as part of P8.

## 12I. P8.4 React front-end first implementation — 15 December 2026

**Status:** Initial React application source and validation plan are committed to \`main\`. No local npm install/build or React browser/hardware test result has been supplied yet. Do not mark P8.4 PASS until the user reports those checks.

### Repository paths

- Application: \`apps/enrollment-web/\`
- Main UI: \`apps/enrollment-web/src/App.tsx\`
- USB/JSON Lines transport: \`apps/enrollment-web/src/lib/protocol.ts\`
- R503 template export/reassembly/integrity: \`apps/enrollment-web/src/lib/templateExport.ts\`
- Web Serial type declarations: \`apps/enrollment-web/src/types/web-serial.d.ts\`
- Vite entry/config/styles: \`index.html\`, \`src/main.tsx\`, \`vite.config.ts\`, \`src/styles.css\`
- App setup: \`package.json\`, \`tsconfig.json\`, \`README.md\`
- Manual test plan: \`tests/P8-Data-Communication/P8.4-react-frontend/README.md\`

### Implemented UI and behavior

1. Web Serial request-port flow at 115200 baud.
2. Protocol 1.0 \`HELLO\` handshake and device identity display.
3. Read-only queries for template count, next available slot, and slot occupancy for slots 1–3.
4. Read-only export via \`EXPORT_TEMPLATE\`, four \`READ_TEMPLATE_CHUNK\` commands, and \`END_TEMPLATE_EXPORT\`.
5. Strict checks for transfer metadata, transfer ID, chunk index, offset, chunk length, Base64 format, exact 1536-byte result, and CRC32.
6. Calculates SHA-256 using Web Crypto for future database integrity comparison.
7. Operator name and SIM-valid-until date fields.
8. Biometric buffer is retained only in a JavaScript \`Uint8Array\` in browser memory after validation; clear action, disconnect, and unmount attempt to zero it.
9. Serial logs redact Base64 biometric chunks. No localStorage, IndexedDB, file download, or raw biometric payload logging is implemented.
10. The app does not send operator metadata or biometric bytes to an API yet. Backend persistence belongs to P8.5.

### Important implementation boundaries

- This React app is separate from, and does not replace, \`tests/host-client/index.html\`; the existing HTML harness remains the already-passed P8.3 regression client.
- P8.4 source is not yet build-verified. The user must run \`npm install\` and \`npm run build\` from \`apps/enrollment-web/\`.
- Browser validation must use Chrome/Edge desktop on localhost or HTTPS, with PlatformIO Serial Monitor closed before opening the same COM port.
- Test both existing occupied slots 1 and 2; expected historical CRC32 values are slot 1 \`0xFDF00704\`, slot 2 \`0x565EAE98\`. SHA-256 values are to be captured from the React app, not assumed.
- After React tests, re-check sensor count and slots read-only: count 2; slots 1 and 2 occupied; slot 3 empty.
- Do not invoke \`ENROLL_COMMIT\`, \`storeModel\`, overwrite, delete, \`deleteModel()\`, or \`emptyDatabase()\`. Preserve slots 1 and 2.
- Keep \`default_envs = p6\`; do not change the PlatformIO default.
- Browser zeroing is best-effort and cannot guarantee erasure of all browser/runtime-managed copies.

### P8 stage numbering

The active execution breakdown is:- P8.1 — R503 export feasibility: PASS.
- P8.2 — firmware template export: hardware PASS for slots 1 and 2.
- P8.3 — existing HTML Host Test Client transfer/reassembly/CRC32: PASS for slots 1 and 2.
- P8.4 — production React front-end: source committed; npm build and browser/hardware tests pending.
- P8.5 — local Node.js + TypeScript API and PostgreSQL BYTEA persistence: not started.
- P8.6 — end-to-end persistence/retrieval/SHA-256 verification: not started.
Relevant commits for the P8.4 source sequence:
- \`355ee506e6396d70ebc1d9709e2d61042d90bdd3\` — package manifest.
- \`db93d454f5ae521664841fad1e23843fc55487f3\` — Web Serial protocol client.
- \`9d91508be07c346ba69de8d66e591e1a6bd59eeb\` — template reassembly and integrity helper.
- \`3347bd762824d95d17bcc6595b041ec6a2f5d821\` — React UI.
- \`fbb1afe8d9afc639a5e55045f3c8c58348adb59c\` — refresh error handling.
- \`2667e20b948e8fb1108f63b42fa139466c5f54cf\` — P8.4 validation plan.
- \`89ec42283e65ff5bb27308ec38c53bf709198700\` — P8 milestone README update.
- \`b47906adca16a00c6086e6b31cee20aed5a7306c\` — project status update.
- \`7dd22f9398df52c443a611bef8751eaa36d4fb42\` — root README update.



## 12J. P8.4 React front-end hardware validation and P8.5 handoff — 15 December 2026

**P8.4 status: PASS for the tested core workflow (React browser + ESP32-C3 + R503 slots 1 and 2).** This supersedes the P8.4 pending statements in 12I.

User supplied React application logs confirming:
- USB connected at 115200 baud; HELLO handshake passed.
- Device identity: `ATOMIC_ENROLLMENT_DEVICE`, `device_id=null`, firmware `1.0.0-dev`, protocol `1.0`, hardware `ESP32-C3`.
- `GET_TEMPLATE_COUNT=2`; slot 1 occupied, slot 2 occupied, slot 3 empty; pre-export `GET_NEXT_AVAILABLE_SLOT=3`.
- React exported slot 1 and slot 2 using `EXPORT_TEMPLATE`, four `READ_TEMPLATE_CHUNK` requests (384 bytes each), and `END_TEMPLATE_EXPORT`.
- Both exports returned 1536-byte metadata, sensor packet payload size 128, 12 sensor packets, and `read_only=true`.
- Slot 1 CRC32: `0xFDF00704`; slot 2 CRC32: `0x565EAE98`. The app calculated SHA-256 for each export; actual digest strings were not included in the supplied log.
- Both `END_TEMPLATE_EXPORT` calls returned `released=true`.
- Serial log output redacted all Base64 chunk payloads as `[REDACTED: BIOMETRIC DATA]`.
- No sensor write, enrollment commit, overwrite, or delete operation was invoked.

The user had already reported that the React app was successfully usable and the TypeScript build fix was committed as `4f6f4b365fe5010710437157378f07dd635baddc` (`Fix P8.4 React frontend TypeScript build errors`). The logs above confirm the hardware export path through the React application for both occupied slots.

Scope caveat: this is a PASS for the exercised desktop/browser and device workflow, not a claim of cross-browser compatibility. The supplied logs do not explicitly demonstrate the manual Clear Biometric Buffer action, disconnect cleanup, or a fresh post-export sensor integrity query; those remain useful additional checks but do not block the core P8.4 export workflow. The SHA-256 values themselves were not captured in the supplied text.

### Current P8 execution status

| Stage | Scope | Status |
|---|---|---|
| P8.1 | R503 export feasibility | PASS |
| P8.2 | ESP32-C3 read-only 1536-byte export | HARDWARE PASS for slots 1 and 2 |
| P8.3 | HTML Host Test Client reassembly and CRC32 | PASS for slots 1 and 2 |
| P8.4 | React + Vite + TypeScript front-end | PASS for tested core workflow; slots 1 and 2 exported with CRC32 and SHA-256 calculation |
| P8.5 | Local Node.js + TypeScript API and XAMPP MySQL/MariaDB persistence | NEXT |
| P8.6 | React → API → MySQL/MariaDB → retrieval/integrity test | NOT STARTED |

### P8.5 preparation findings

Repository inspection on `main` confirms:
- React app path: `apps/enrollment-web/`.
- Existing frontend keeps verified template bytes in `VerifiedTemplate.bytes: Uint8Array` in browser memory and exposes `metadata`, `crc32Hex`, and `sha256Hex`.
- Operator metadata currently consists of `operatorName` and `simValidUntil` local React state; it is not sent to a backend.
- React must call a local Node.js + TypeScript API; it must never connect directly to MySQL/MariaDB.
- The user selected SQL from XAMPP; use the bundled MySQL/MariaDB engine. Template binary is stored as `VARBINARY(1536)`; database credentials remain backend-only.
- No API/backend directory or API integration exists in the inspected frontend package yet.
- P8.5 must be designed around an explicit request contract, parameterized SQL, input validation, transactions, and an audit trail. Normal list/detail responses must not return biometric bytes.
- P8.5 should persist only the already-exported template bytes and operator metadata; it must not call fingerprint sensor write/store/delete functions.
- Keep `default_envs = p6`, preserve sensor slots 1 and 2, and do not upload firmware as part of P8.5.


## 12K. P8.5 XAMPP SQL database decision and initial schema — 15 December 2026

- User explicitly selected SQL because they are familiar with it and already have XAMPP installed.
- Replace the previous PostgreSQL/Laragon proposal for P8.5 with **MySQL/MariaDB from XAMPP**. Do not continue implementing PostgreSQL or `BYTEA` for this milestone.
- New directory: `apps/enrollment-api/`.
- Committed `apps/enrollment-api/database/schema.sql`, creating database `atomic_enrollment` and three InnoDB tables:
  - `enrollment_operators`: operator name, SIM validity date, active/suspended status and timestamps.
  - `biometric_templates`: operator FK, R503 model/format, exact template bytes in `VARBINARY(1536)`, byte length, SHA-256 binary digest, CRC32, source device ID/slot and timestamp.
  - `enrollment_audit_logs`: event type, nullable operator/template references, source device/slot, request ID, details and timestamp. No biometric payload is written to audit details.
- Committed `apps/enrollment-api/README.md` describing phpMyAdmin import steps and initial API contract.
- API contract: POST `/api/v1/enrollments` validates operator fields and Base64 template, independently checks 1536-byte length, CRC32 and SHA-256, then inserts operator/template/audit in one transaction. GET list/detail endpoints return metadata only. Explicit template retrieval endpoint is reserved for P8.6 integrity testing.
- SQL schema and documentation are committed on `main`: schema commit `5afb3ff0c98915fa85b80498940f0f73c487a9bc`; API README commit `57b30b966b75b00d524aca8b762e63dc64b38957`; P8 milestone documentation commit follows in repository history.
- P8.5 API implementation, XAMPP import verification and React-to-API integration are not yet complete. Do not claim database is installed or tested locally.
- Continue to preserve sensor slots 1 and 2. Only persist the existing verified export bytes; do not add sensor-side store/overwrite/delete operations.

### P8.5 API source implementation — 15 December 2026

- Added Node.js + TypeScript Express API package in `apps/enrollment-api/` with `mysql2`, `dotenv`, `cors`, TypeScript and `tsx`.
- Added `.env.example` for XAMPP defaults (127.0.0.1:3306, database `atomic_enrollment`, root user with blank password as an editable local default). `.env` and build artifacts are ignored by `.gitignore`.
- `src/db.ts`: MySQL connection pool, UTF-8, date strings, bounded connection count.
- `src/integrity.ts`: strict canonical Base64 decoding, exactly 1536-byte validation, independent CRC32 and SHA-256 calculation/comparison.
- `src/server.ts`: localhost-bound API on port 3001; `/health`; POST `/api/v1/enrollments` with parameterized SQL and one transaction inserting operator, binary template and audit row; GET list/detail endpoints that omit biometric bytes; explicit GET `/api/v1/enrollments/:id/template` returning the latest template for the operator for P8.6 integrity verification.
- The API never logs request bodies or template bytes; its decoded request buffer is zeroed in `finally`. The API is unauthenticated and must remain bound to localhost for this development milestone.
- API setup, SQL import instructions, payload shape and endpoint contract are documented in `apps/enrollment-api/README.md`.
- Source implementation has been committed to `main`, but has NOT yet been installed, built or tested on the user's machine. Do not claim API build, XAMPP connection or database persistence passed.
- Next gate: user pulls latest `main`, imports `schema.sql` through phpMyAdmin, installs API dependencies, runs typecheck/build and `/health`; fix any reported errors before integrating React.

### P8.5 user-confirmed backend validation and React API integration — 15 December 2026

User supplied local PowerShell evidence:
- `GET http://127.0.0.1:3001/health` returned `{status: ok, service: atomic-enrollment-api, database: connected}`.
- `npm run typecheck` in `apps/enrollment-api/` completed without TypeScript errors.
- `npm run build` in `apps/enrollment-api/` completed successfully.
- `npm run dev` started API at `http://127.0.0.1:3001`.
- This confirms backend typecheck/build and API-to-database connectivity. It does not prove schema inserts or template persistence/retrieval.
React P8.5 integration committed:
- Added `apps/enrollment-web/src/lib/api.ts`, a separate HTTP client with `VITE_API_BASE_URL` defaulting to `http://127.0.0.1:3001`.
- Added `apps/enrollment-web/src/vite-env.d.ts` for Vite environment typing.
- Updated `App.tsx`: after read-only export and local CRC32/SHA-256 verification, user can explicitly press `Save enrollment to database`. The request contains operator name, SIM validity, device ID (nullable), selected sensor slot, template format/length, CRC32, SHA-256 and Base64 bytes.
- On successful save, the retained browser template byte buffer is zeroed and released; UI keeps only verification metadata and database IDs. On failure, template remains available for retry until user clears/disconnects.
- `protocol.ts` and `templateExport.ts` were not changed; USB communication and R503 export responsibilities remain isolated.
- Updated frontend README and P8 milestone documentation. React frontend build and browser save/retrieval have not yet been run by the user for this integration revision.- P8.5 remains IN PROGRESS pending frontend build and browser API save test. P8.6 remains pending until database retrieval is compared against original template byte length, CRC32 and SHA-256. Preserve R503 slots 1 and 2; no sensor writes/deletes.

- Follow-up correctness fix: the React API save handler uses `template.metadata.slot` from the verified export result rather than the current slot dropdown selection, preventing a UI selection change after export from misattributing the biometric template source slot.
- P8.5 integration source commit sequence: API client `16077136cc2b810e7d708129ff5fc12abcf59c67`; Vite env typing `7c6878870416feb8876cedc89f4468231684c5d5`; React integration `355278086274448998b24526eec76b0ced82a1d9`; verified source-slot fix `0f3dab8a89d799dbb4c2852af5f3f015f03a78e8`.
- Current next user action: pull latest `main`, run `npm run build` in `apps/enrollment-web`, then test one explicit save from an occupied R503 slot to the local API. Confirm the row metadata in phpMyAdmin without selecting/displaying `template_data`. Then perform P8.6 retrieval and compare exact length, CRC32 and SHA-256.


## 12L. P8.5 React-to-XAMPP-MySQL persistence confirmed; P8 test folders completed — 15 December 2026

**New user-confirmed milestone:**
- React frontend successfully reached the local Enrollment API after resolving CORS.
- Root cause was origin mismatch: Vite was served at `http://127.0.0.1:5173`, while backend default CORS allowed only `http://localhost:5173`.
- User added/updated local `apps/enrollment-api/.env`:
  `WEB_ORIGIN=http://127.0.0.1:5173,http://localhost:5173`.
- Backend was restarted and the React save workflow then succeeded.
- User explicitly confirmed that enrollment data/template was successfully entered/saved in the XAMPP MySQL database.
- P8.5 is therefore **PASS for the exercised database-save workflow**. Do not overstate this as a verified read-back round-trip: P8.6 remains pending until retrieved bytes are checked for exact 1536-byte length and matching CRC32 + SHA-256.
- Earlier user-supplied backend checks remain valid: TypeScript typecheck PASS, build PASS, and `GET /health` returned `status=ok`, `database=connected`.
- API is unauthenticated and must remain bound to localhost; do not expose it to LAN/public networks.

**P8 documentation folder structure on GitHub `main`:**
- Canonical directory spelling is `tests/P8-Data-Communication/` (capital C in Communication).
- The parent directory and P8.1/P8.4 reports existed, but P8.2 and P8.3 individual report directories were absent. Added:
  - `P8.2-firmware-template-export/README.md`
  - `P8.3-host-client-transfer/README.md`
  - `P8.5-local-api-mysql/README.md`
  - `P8.6-end-to-end-persistence/README.md`
- Updated parent P8 README with corrected milestone numbering, status table, links and XAMPP/MySQL architecture. P8.2 = firmware export; P8.3 = HTML Host Test Client; P8.4 = React frontend; P8.5 = local API + MySQL save; P8.6 = database retrieval/integrity.
- Root README and `docs/project-status.md` must reflect MySQL/XAMPP (not stale PostgreSQL/Laragon wording) and the new status. Keep `default_envs = p6`, preserve R503 slots 1 and 2, and avoid sensor writes/deletes.
- P8.2 evidence: both slots exported as 1536 bytes, 12 sensor packets at 128-byte payload, four 384-byte chunks; CRC32 slot1 `0xFDF00704`, slot2 `0x565EAE98`; END released cache for both.
- P8.3 evidence: host harness reassembled both 1536-byte templates and CRC32 passed; payload redacted.
- P8.4 remains PASS for tested core React export workflow; not a cross-browser compatibility claim.


## 20. P8.5 database persistence confirmation and P8.6 next gate (15 December 2026)

- User confirmed that the React enrollment workflow successfully inserted an enrollment into the local XAMPP MySQL database after correcting the frontend/backend CORS origin mismatch.
- The API backend was running at `http://127.0.0.1:3001`; backend default CORS origin had been `http://localhost:5173`, while the frontend used `http://127.0.0.1:5173`. Local `.env` was corrected to allow both origins:
  `WEB_ORIGIN=http://127.0.0.1:5173,http://localhost:5173`.
- P8.5 status: **USER-CONFIRMED PASS for the tested database insert**. The user had earlier confirmed API typecheck/build and `/health` database connectivity. Do not overstate this as retrieval/integrity PASS.
- P8.2 status: **HARDWARE PASS** for R503 slots 1 and 2 (1536-byte export, bounded firmware cache, four 384-byte USB chunks).
- P8.3 status: **PASS** for slots 1 and 2 (Host Web Serial four-chunk reassembly and CRC32).
- P8.4 status: **PASS for tested React export/verification workflow**.
- P8.6 remains pending: read back the saved template via `GET /api/v1/enrollments/:operator_id/template`, independently calculate byte length, CRC32 and SHA-256 in memory, and compare with the stored metadata and original React verification metadata. Never print Base64 or raw biometric bytes.
- User explicitly reported that `tests/P8-Data-communication` did not exist. A documentation file has now been added at `tests/P8-Data-communication/P8.6-database-retrieval.md`; this establishes the folder in Git. Earlier P8.2/P8.3 test outcomes remain as recorded above; do not imply that prior test artifacts existed in that folder.
- P8.6 read-back is API/database-only and must not interact with or mutate the R503 sensor.
- Continue on `main`; preserve `default_envs = p6`; preserve fingerprint slots 1 and 2; no sensor writes/deletes; no firmware upload without fresh explicit approval.


## 12M. P8.6 read-back script result and P8 responsibility boundary — 15 December 2026

- User reports running the P8.6 PowerShell retrieval script and the SQL metadata query. The only supplied console result was `P8_6_RESULT: 'PASS'`.
- The script computes retrieved byte length, CRC32 and SHA-256, then compares these against the metadata returned by the API. Record this as **read-back script PASS against API metadata**, not automatically as strict end-to-end equality against the original React pre-save digests.
- The SQL query output was not supplied for review. Operator/template relation, 1536-byte stored length, CRC32/SHA-256 metadata, source slot and matching `ENROLLMENT_STORED` audit row therefore remain unconfirmed in reviewed evidence.
- P8.6 final closure remains pending SQL metadata/audit review and direct comparison against original React digest values if available. Never request or accept `template_data`, Base64 or raw biometric bytes.
- User clarified that P9 operator lifecycle/business features are outside their responsibility. Their scope is ensuring **HARDWARE and DATABASE can communicate**: R503 ↔ ESP32-C3 ↔ USB ↔ React test frontend ↔ local API ↔ XAMPP MySQL, including persistence/read-back integrity. Do not propose P9 as the next user-owned development milestone.
- Agreed next action is P8 release verification/documentation only: reconcile README, project status, P8 index, P8.6 report and this memory; preserve evidence boundaries.
- P8 evidence status: P8.1 PASS; P8.2 HARDWARE PASS slots 1/2; P8.3 PASS slots 1/2; P8.4 PASS for tested core workflow; P8.5 USER-CONFIRMED PASS for exercised database save; P8.6 script PASS against API metadata, final SQL/audit/original-digest confirmation pending.
- Keep `default_envs = p6`; preserve R503 slots 1 and 2; no sensor writes/deletes; no firmware upload without fresh explicit approval. Local API is unauthenticated and localhost-only; do not expose it to LAN/public.


## 12N. P8 release verification documentation completed — 15 December 2026

- Reconciled root `README.md`, `docs/project-status.md`, P8 test index, P8.6 report, React app README and this project memory with the latest user-supplied evidence.
- Added `tests/P8-Data-Communication/P8-release-verification.md` documenting stage results, static source/configuration review, release disposition, and remaining evidence boundaries.
- Static review confirmed `platformio.ini` still has `default_envs = p6`; API defaults to loopback; SQL statements are parameterized; template validation checks canonical Base64, exact 1536-byte length, CRC32 and SHA-256; template bytes are stored as `VARBINARY(1536)`; list/detail endpoints omit template bytes; the explicit P8.6 retrieval route returns Base64 only for controlled integrity testing.
- Static review is not a fresh build/runtime/hardware test. The final integrated React production build is not independently evidenced in the supplied logs.
- Operational caution: keep `API_HOST=127.0.0.1` and `DB_HOST=127.0.0.1`; do not expose unauthenticated API port 3001 or the Base64 template retrieval endpoint to LAN/public networks. JavaScript Base64 strings cannot be reliably zeroed.
- P8.6 remains partial until the SQL metadata/audit result and original pre-save React digest comparison are confirmed. User scope remains hardware-to-database communication; no P9 lifecycle/business development.


## 12O. P8.6 SQL metadata/audit query confirmed — 15 December 2026

- User supplied phpMyAdmin query result for `atomic_enrollment`, filtering operator ID 1.
- Confirmed row: operator_id=1, operator_name=`paijo`, template_id=1, template_length=1536, template_format=`r503-template-1536-byte-v1`, crc32=`FDF00704`, source_slot=1, event_type=`ENROLLMENT_STORED`, and populated request_id `09a2efff-548f-40a4-aa03-19a2d81e182d`.
- The stored CRC32 matches the known P8 slot-1 export value `0xFDF00704`.
- SHA-256 database field is populated; phpMyAdmin truncated the HEX display in the pasted result, so the full 64-character digest was not visually reviewed.
- Combined with the earlier user-supplied `P8_6_RESULT: 'PASS'` (retrieved length/CRC32/SHA-256 checked against API-returned metadata), this confirms P8.6 PASS for the exercised database retrieval/integrity and SQL metadata/audit checks.
- P8.1–P8.6 now PASS for documented/exercised scopes. Do not claim the complete SHA-256 string was visually checked in phpMyAdmin.
- This is the final device hardware-to-database communication milestone; P9 operator lifecycle/business workflows are outside the user's responsibility.
- Preserve R503 slots 1 and 2; no sensor writes/deletes or firmware uploads without fresh explicit approval; keep `default_envs = p6` and the API localhost-only.


## 12P. Versioned firmware release workspace created — 15 December 2026

- Created the release workspace directly on `main` in commit `42d6c6b861a438bde0d11de6173b4b507b744555`.
- Release layout: `release/build/1.0.0/README.md` and `release/src/1.0.0/`.
- The build README is the changelog/build-record location. No `.bin` was fabricated or added; a binary belongs there only after an actual verified build.
- The source snapshot contains `.gitignore`, `platformio.ini`, the complete `include/` tree, and the complete firmware `src/` tree, preserving the existing pinned dependencies and `default_envs = p6`.
- Source snapshot README records baseline revision `96a22af7d817ffbbc64d9faa30dff559e01f2e34`; firmware identity in source is `1.0.0-dev`, while the versioned workspace folder is `1.0.0` as agreed.
- Future tuning for this version is to happen in `release/src/1.0.0/`; do not silently modify the root development source. Build output goes to `release/build/1.0.0/` only after build verification.
- No firmware build, upload, or sensor persistent operation was performed when creating this workspace.

---

## 2026-12-15 — A.T.O.M. Enrolment Device 1.0.0 guided workflow tuning

The versioned workspace now contains the complete software stack:
- `release/src/1.0.0/src/` — ESP32-C3 firmware.
- `release/src/1.0.0/apps/enrollment-web/` — React dashboard snapshot.- `release/src/1.0.0/apps/enrollment-api/` — Node.js API and SQL schema snapshot.
- `release/build/1.0.0/README.md` — versioned change/build log.

All tuning changes for this task are isolated under `release/src/1.0.0/`; root development source and `platformio.ini` default environment remain unchanged (`default_envs=p6`). No `.bin` has been generated.

### Requested enrollment behavior implemented in source (verification pending)
1. Start Enrollment calls `ENROLL_PREPARE`; R503 LED enters blue breathing mode and OLED displays centered `ENROLLMENT STARTED` with a 32x32 outlined icon placeholder.
2. Operator metadata fields become enabled after enrollment starts; Fingerprint Capture is enabled only after name and SIM validity are provided.
3. Dashboard prompts right-thumb placement; OLED shows `PLACE YOUR RIGHT THUMB` with a 32x32 placeholder. R503 LED turns purple while finger is detected.
4. After first image capture, dashboard asks user to lift the right thumb; OLED shows `REMOVE YOUR RIGHT THUMB`.
5. After a detected finger-removal transition, dashboard prompts the same finger again; OLED shows `PLACE SAME FINGER`; touch feedback is purple.
6. Firmware runs `createModel()` to match the two captures, then stores the model in a temporary R503 slot.
7. Temporary allocation starts at slot 3; slots 1 and 2 are protected from allocation and deletion.
8. The dashboard exports and verifies the temporary template, then sends it to the local API. Database failure does not trigger sensor deletion.
9. After API/database success, dashboard requests `ENROLL_DELETE_TEMPORARY`. Firmware restricts deletion to the committed prepared slot, checks the R503 index table before and after deletion, and reports success only when the slot is verified empty.
10. Firmware persists only the temporary slot number in ESP32 NVS before attempting sensor storage (no biometric bytes are placed in NVS), restoring pending cleanup metadata after reboot.
11. Dashboard displays `Enrollment success.`, OLED displays `ENROLLMENT SUCCESS`, and R503 holds blue flashing feedback only after DB persistence and verified sensor cleanup.
12. If database save succeeds but sensor deletion fails, the dashboard retains the database confirmation and offers cleanup retry without creating a duplicate database row. If USB disconnects after capture, a re-export recovery action is available while the page remains open.

### Important remaining limitations / verification status
- Source changes are committed, but no PlatformIO firmware build, React production build, browser test, hardware test, OLED/LED visual check, or end-to-end DB regression has yet been run for this tuning revision.
- Browser-page reload recovery for an outstanding NVS temporary-slot marker is not yet implemented. While the page remains open, USB disconnect/reconnect and device reboot can be reconciled using retained page state.
- The 32x32 OLED icons are outlined placeholders only; user-provided artwork has not yet been integrated.
- No firmware upload was performed. Do not upload without fresh explicit approval.
- No sensor destructive operation or physical fingerprint deletion was performed during source editing; slot deletion is only new firmware logic and requires future explicit hardware test approval.
- Keep slots 1 and 2 protected, keep `default_envs=p6`, and do not claim release readiness until fresh build + regression evidence exists.

Current source workspace is on GitHub `main`; the release build directory still contains no firmware binary.


## 2026-12-15 — 1.0.0 idle interaction and power-management tuning

- User confirmed the prior guided enrollment, cancel flow, hardware and frontend are working. The next tuning is additive and must preserve the verified baseline.
- Commits: `6f93780e1b3f8ba74662f30eee99e6ee347b7827` (idle emoji/power features) and `0c014ede3303d77227602ed71181aade58cb00d0` (GPIO6 touch wake refinement).
- Updated source paths are confined to `release/src/1.0.0/`; root source and `default_envs = p6` remain unchanged.
- After second capture, dashboard and OLED show `Remove your finger`; frontend waits for `GET_STATUS.finger_present=false` before sending `ENROLL_COMMIT`.
- After verified DB persistence and temporary-slot cleanup, OLED success screen returns to idle after 5 seconds; dashboard success notice also changes after 5 seconds.
- Idle OLED shows `A.T.O.M`, `ENROLLMENT DEVICE`, USB connected/waiting, and sensor ready/error.
- After 30 seconds without dashboard commands or touch, happy animation plays once, followed by random idle animations at 10 FPS.
- Touch reactions use 8 runtime bitmap headers generated from existing `src/emoji` assets and stored in PROGMEM: happy, smile, giggle, love, adore, angry, furious, irritated.
- Normal touch reaction: random love/adore/happy. Repeated touch threshold: 5 touch edges within 10 seconds; angry/furious/irritated reaction window is 3.5 seconds.
- After 2 minutes without dashboard commands or touches, with no finger held, OLED and R503 aura LED turn off. Dashboard command wakes display; active-low R503 WAKEUP GPIO6 wakes it on touch and restores idle status. Touch-wake reaction is suppressed until the finger is lifted.
- CI run 11 was started for commit `0c014ede3303d77227602ed71181aade58cb00d0`; at last check dashboard and API build jobs passed, PlatformIO P8 firmware build was still in progress. Do not claim full CI success until the run concludes.
- No firmware upload or physical persistent fingerprint operation was performed during this source update. Preserve slots 1 and 2. Do not publish a firmware binary unless an actual successful build artifact is available.


### Follow-up — five-second success hold and CI evidence

- Latest source commit: `c58ca7b544520bf7d1acf49e07dbf2d75ab9976a`.
- Firmware now rejects a new `ENROLL_PREPARE` while the 5-second success screen is active; dashboard Start Enrollment is disabled for the same 5-second cooldown.
- CI run #11 for source commit `0c014ede3303d77227602ed71181aade58cb00d0` completed successfully: PlatformIO P8 firmware build, firmware artifact staging/upload, React production build, and API typecheck/build all passed.
- CI run #12 for latest commit `c58ca7b544520bf7d1acf49e07dbf2d75ab9976a` was queued/in progress at last check. Dashboard and API build steps had passed; firmware job was still running.
- Run #11 artifact `ATOMIC-ENROLLMENT-DEVICE-1.0.0` is available in GitHub Actions for 30 days. It predates only the final success-cooldown guard; do not represent it as the exact binary for commit `c58ca7b`.
- No firmware has been uploaded to the physical ESP32-C3. Hardware behavior, OLED animation timing, GPIO6 wake behavior, R503 LED sleep/wake, and end-to-end enrollment regression remain for user testing.


### Final CI confirmation — latest tuning source

- Latest source commit `c58ca7b544520bf7d1acf49e07dbf2d75ab9976a` completed CI run #12 successfully.
- Run #12 passed PlatformIO ESP32-C3 P8 build, firmware artifact staging/upload, React production build, and API typecheck/build.
- Latest CI artifact: `ATOMIC-ENROLLMENT-DEVICE-1.0.0`, 287,919 bytes, artifact ID `16857044471`, available until 2027-01-14.
- CI evidence: https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49497346205
- The artifact is built from the latest tuning source. Hardware visual/behavioral verification remains pending user test; no upload or sensor persistent action was performed by the assistant.


## 2026-12-15 — USB handshake, touch-duration and idle emoji refinement

- OLED USB state now follows the authorized protocol session: it remains `waiting for USB` until a valid HELLO request/response activates the session, then shows `USB connected`. A confirmed session detach returns it to waiting.
- Touch reactions are classified by duration: shorter than 500 ms is a tap; 500–999 ms is neutral; 1,000 ms or longer restores idle status while held. Reactions are registered on release, preventing a long hold from being counted as repeated taps.
- Repeated short taps remain five taps in a rolling 10-second window; angry/furious/irritated reaction duration remains 3.5 seconds.
- After 30 seconds idle, happy plays first, followed by random evil, giggle, laughing, scared, sick, sleepy, smile, sneeze, squint and weeping animations at 10 FPS.
- Added runtime PROGMEM headers for the eight missing idle emoji assets. A touch that wakes sleep remains suppressed until release and only restores idle status.
- Source committed directly to `main`; CI and physical behavior verification are pending. No firmware upload or persistent R503 template operation was performed. Slots 1 and 2 remain protected; root `default_envs=p6` remains unchanged.


## 2026-12-15 — Idle emoji simplification and fingerprint mismatch handling
- Removed touch-triggered emoji reactions. All 16 runtime emoji assets are now one random idle animation pool. After 30 seconds idle, an emoji is selected randomly and subsequent animations remain random. Any touch while an idle emoji is displayed immediately returns the OLED to idle status. Touch during sleep still wakes the display and is suppressed until finger release.
- When ENROLL_COMMIT returns FINGERPRINTS_DO_NOT_MATCH, firmware displays “FINGER NOT MATCH” for 2 seconds, then “ENROLLMENT FAILED” for 1 second, each with the existing 32x32 placeholder. R503 red flashing feedback lasts 3 seconds.
- This mismatch is generated by createModel() before temporary model persistence. Firmware therefore resets only volatile capture/preparation state; no sensor template deletion is needed for this specific error.
- Dashboard recognizes the mismatch, waits for the 3-second device sequence, clears operator metadata and capture/recovery state, and requires a fresh enrollment start.
- Existing recovery/deletion verification remains unchanged for failures after a temporary template has actually been stored. Slots 1 and 2 remain protected. No hardware operation was executed.
- Pending validation: PlatformIO P8 build, React dashboard typecheck/production build, and user hardware test.


## 2026-12-15 — Dashboard auto-cancel correction for fingerprint mismatch
- Root cause confirmed in `apps/enrollment-web/src/lib/protocol.ts`: `sendCommand()` resolves the serial response internally, then throws an `Error` containing `data.code` whenever response status is not `ok`. Therefore the previous `runGuidedCapture()` branch that expected to inspect `commit.status !== "ok"` was unreachable for `FINGERPRINTS_DO_NOT_MATCH`; execution went directly to the generic catch, leaving `enrollmentStarted` and the prepared-slot UI state active.
- Dashboard now recognizes the thrown `FINGERPRINTS_DO_NOT_MATCH` error in the guided-capture catch, waits for the firmware's 3-second OLED/LED failure sequence, refreshes device state, then unconditionally clears dashboard capture/preparation state and operator metadata. Start Enrollment becomes available again and Fingerprint Capture stays disabled until a new session is started and metadata is re-entered.
- No `ENROLL_CANCEL` or sensor delete command is sent for this mismatch: firmware already resets volatile preparation after `createModel()` fails before temporary template storage. Existing stored-template cleanup and DB-confirmed deletion rules are unchanged.
- Source change committed on `main`; React/CI and physical hardware regression are pending. No firmware upload or persistent R503 operation was performed. Slots 1 and 2 remain protected.


## 2026-12-15 — Two-finger enrollment (RIGHT_THUMB + LEFT_THUMB)- User decision: each operator must register both thumbs; RIGHT_THUMB is recorded first, LEFT_THUMB second. Both are equal credentials and can independently authenticate with identical access rights. There is no primary/backup distinction.
- Implemented in versioned release/src/1.0.0/ only:
  - Firmware OLED prompt state accepts finger_position and renders right/left-specific place, lift and second-capture prompts.
  - React captures/saves RIGHT_THUMB, cleans and verifies its temporary R503 slot, then asks the admin to start the LEFT_THUMB stage using the same operator metadata and operator ID. Final success occurs only after left-thumb persistence and verified cleanup.
  - Fingerprint mismatch resets only the current finger stage; a previously saved right-thumb record and operator metadata are retained.
  - API first POST creates an incomplete operator with RIGHT_THUMB; second POST attaches LEFT_THUMB to the same operator. API enforces right-first order, one record per operator/finger position, and unchanged operator name/SIM validity. Detail/read-back exposes finger position; template retrieval accepts ?finger_position=RIGHT_THUMB|LEFT_THUMB.
  - SQL schema adds enrollment_operators.enrollment_status, biometric_templates.finger_position, and unique (operator_id, finger_position).
  - Existing DB migration: release/src/1.0.0/apps/enrollment-api/database/migrations/002_two_finger_enrollment.sql. Back up first, check preflight query (must show no operator with >1 legacy template), then run once.
- Added test plan tests/P8-Data-Communication/P8.7-two-finger-enrollment/README.md.- Commits on main during implementation include API 00e72f8, schema 6861853, migration 3ad8107, API types 521e3bf, firmware prompt 62dec3e, dashboard a4a1464, API order enforcement 0becb0b, docs and test plan through df909ce.
- CI, SQL migration on the user's XAMPP DB, and hardware test remain unverified. No firmware uploaded; no persistent sensor operation performed; slots 1 and 2 remain protected.


## 2026-12-15 — Two-Finger Batch Enrollment workflow revision

- User approved replacing the P8.7 sequential-save UX with **one Start Enrollment → capture RIGHT_THUMB → capture LEFT_THUMB → one Save Enrollment**.
- P8.7 remains PASS for the earlier sequential workflow based on user confirmation. P8.8 is a separate new regression gate and must not inherit P8.7 PASS.
- Current source changes are confined to `release/src/1.0.0/`; root source and `default_envs = p6` remain unchanged.
- Dashboard now stages both exported/verified templates in RAM and calls one batch endpoint only after both are ready. Operator metadata is entered once.
- New API endpoint `POST /api/v1/enrollments/batch` validates exactly RIGHT_THUMB then LEFT_THUMB, distinct temporary source slots >=3, both template integrity payloads, and persists one operator + two templates + one `ENROLLMENT_BATCH_STORED` audit event in one SQL transaction. `enrollment_status` becomes complete only on successful commit. Existing single-template endpoint remains for P8.7 compatibility.
- Batch endpoint accepts a stable UUID derived from both SHA-256 digests and operator metadata; retry after a lost response returns the existing batch result instead of creating another operator.
- Firmware temporary-slot recovery now tracks up to two R503 temporary slots in ESP32 NVS, permits a second `ENROLL_PREPARE` after first temporary commit, authorizes cleanup by tracked slot, and supports idempotent retry when a slot is already empty. Slots 1 and 2 remain protected.
- After database confirmation, dashboard cleans both temporary slots and verifies each empty. Partial cleanup retry must not repeat the batch database POST. Cancellation before save cleans all staged temporary slots and creates no database record.
- New test plan: `tests/P8-Data-Communication/P8.8-two-finger-batch-enrollment/README.md`. P8 index now records P8.7 PASS and P8.8 source-implemented/build-and-regression-pending.
- Source commits during this revision include API batch endpoint `44b742e`, API types `c43b5b5`, firmware multi-slot tracking `247986c`, firmware preparation reset `fd9021c`, dashboard batch flow `7a109c3`, and subsequent recovery/idempotency/docs fixes through `bd0a643`.
- GitHub Actions run `49521069675` was observed in progress for an intermediate commit; it is not evidence for the final source revision. Recheck CI against current main HEAD.
- No fresh PlatformIO build, React/API build, XAMPP batch transaction test, or physical R503 regression has yet been confirmed. No firmware upload or physical persistent sensor operation was performed by the assistant.
- Preserve slots 1 and 2, keep API localhost-only, do not expose template bytes, and do not claim P8.8 PASS until the full positive/negative test sequence passes.


### Batch request idempotency refinement
- Corrected the batch request UUID design: generate a random UUID once per enrollment session and keep it in browser `sessionStorage` (not biometric data). Do not derive the UUID from fingerprint hashes; doing so could incorrectly collapse a later, legitimate re-enrollment of the same fingers/operator metadata into a prior batch.
- On reload, the dashboard reads the same per-session UUID and checks `GET /api/v1/enrollments/batch/:requestId` before attempting template recovery. If a committed batch is found, it retries only outstanding R503 cleanup.
- The stable request UUID is cleared from session storage only after complete cleanup or explicit cancellation.


### P8.8 automated build evidence
- Firmware source revision `9be8c2e25ccda1793a498be798a27bca3f9893bf` passed the ESP32-C3 P8 PlatformIO build in completed GitHub Actions run `49521754692`.
- Current React dashboard source revision `6771c0d9d4df0494e62ebb381d1d27c40773dc99` passed the production build in run `49522572082`.
- Current Node API source (including the metadata-only batch recovery lookup and Express route-param type fix) passed typecheck and production build in run `49522572082`.
- Run `49522572082` firmware job was still running at the time of the latest poll; the exact current firmware source had already passed in run `49521754692`.
- Therefore automated component build checks are PASS. P8.8 end-to-end XAMPP transaction, actual ESP32-C3/R503 operation, cleanup recovery and negative tests remain pending user verification. No firmware upload or physical sensor persistent operation was performed by assistant.

- Follow-up: full GitHub Actions run `49522572082` completed successfully with all three jobs PASS (ESP32-C3 P8 PlatformIO, React production build, API typecheck/build). This is the complete automated CI result for the batch source revision tested in that run. P8.8 hardware and XAMPP regression remains pending.

## 2026-12-15 — Repository cleanup and P8.8 stable baseline handoff

## 2026-12-15 — Repository cleanup and P8.8 stable baseline handoff

### Canonical repository and structure
- Canonical repository: `endyarfian/ENROLLMENT-DEVICE`; canonical URL: https://github.com/endyarfian/ENROLLMENT-DEVICE.
- Work on `main`; do not create branches unless explicitly requested.
- Current main HEAD after unused emoji cleanup: `12d3e79001752ec29952e669d51f4fe8d73e06b8`.
- Root `apps/` was removed intentionally. Do not recreate it. Maintained React dashboard and Node API live only under `release/src/1.0.0/apps/`.
- Root P0–P8 PlatformIO environments and historical tests remain. Root `platformio.ini` default is `p6`; keep it unchanged.
- Versioned 1.0.0 source work is confined to `release/src/1.0.0/`; release build notes/artifact records live in `release/build/1.0.0/`.
- Unused source/legacy emoji headers were removed. Exactly 16 runtime headers remain under `release/src/1.0.0/src/emoji/runtime_*.h`; they are used by P8 firmware.
- Do not delete release applications, P0–P8 config, tests, or runtime emoji assets during cleanup.

### Stable P8.8 baseline — user-confirmed
- User confirmed the P8.8 two-finger batch enrollment workflow behaves as expected and is stable.
- Flow: one Start Enrollment → capture RIGHT_THUMB → capture LEFT_THUMB → one Save Enrollment → one SQL transaction → cleanup and verify both temporary R503 slots.
- Both thumbs have equal authentication authority; RIGHT_THUMB is only the required enrollment order.
- Both verified exports are staged before the one batch API POST. Database transaction creates one operator, two finger-template rows and one batch audit event.
- After DB confirmation, both tracked temporary sensor slots are deleted and independently verified empty. Partial cleanup retry does not repeat DB POST.
- Request UUID is random per session and stored in browser sessionStorage; it contains no biometric data and supports idempotent retry.
- Fingerprint mismatch aborts the whole session; do not preserve one finger as a partial enrollment.
- R503 slots 1 and 2 remain protected; temporary allocations start at slot 3.
- P8.1–P8.8 are recorded PASS for their documented/user-confirmed scopes. P8.7 remains the historical sequential-save test; P8.8 is the current batch baseline.
- CI run #63 (https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49549790721) passed all jobs for exact P8.8 source baseline commit `12d3e79001752ec29952e669d51f4fe8d73e06b8`: ESP32-C3 P8 PlatformIO build, React production build, Node API typecheck/build.
- Latest completed CI run #64 (https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49551680344) also passed all three jobs after a documentation-only release workspace update. CI does not imply firmware upload.
- No firmware upload has been performed by the assistant. User runs local VS Code/PlatformIO uploads; never upload without fresh explicit approval.

### Hardware baseline
- Board: ESP32-C3 SuperMini 16-pin; PlatformIO target `esp32-c3-devkitm-1`.
- OLED: SSD1306 128×64 I2C, address 0x3C; SDA GPIO0, SCL GPIO1.
- R503 UART 57600 baud: sensor TXD → ESP GPIO4; sensor RXD ← ESP GPIO5.
- R503 WAKEUP active LOW → ESP GPIO6 INPUT_PULLUP.
- USB CDC 115200 baud; PlatformIO upload speed 460800 baud.
- Idle display: after 30 seconds inactivity, happy animation first then random selection from 16 runtime emoji assets. Touch during animation restores idle status.
- After 2 minutes without dashboard commands or touch, with no finger held, OLED and R503 aura LED turn off. Dashboard command or active-low WAKEUP touch wakes display; touch wake suppressed until finger release.
- Success is displayed for 5 seconds only after database persistence and verified cleanup of temporary sensor template(s).

### Sensor #1 — unresolved integration diagnosis
- User explicitly authorized clearing all templates on Sensor #1; database was confirmed zero before/after. Do not run erase again.
- Recovery firmware `src/recovery/erase_r503.cpp` calls `emptyDatabase()` on boot; never reflash/run it again as routine recovery.
- Raw diagnostics on Sensor #1 repeatedly received valid ACKs for GET_PARAMETERS, GET_TEMPLATE_COUNT (zero) and VERIFY_PASSWORD using default password.
- However, normal P8.8 firmware integration after USB handshake has still reported `SENSOR_UNAVAILABLE`; Sensor #2 worked on the same ESP32-C3/circuit. This remains unresolved and sensor-specific. Raw command ACKs do not prove full P8.8 initialization or enrollment.
- Do not claim Sensor #1 repaired; do not perform further destructive sensor operations without explicit authorization.

### Local cleanup state (user's Windows workspace)
- User ran `git status --short --untracked-files=all` from `release/`, then `git pull origin main`; result was already up to date and `Test-Path .\apps` returned False.
- Untracked local leftovers reported:
  - `../apps/enrollment-api/package-lock.json`
  - `../apps/enrollment-web/package-lock.json`
  - `src/1.0.0/apps/enrollment-api/package-lock.json`
  - `src/1.0.0/apps/enrollment-web/package-lock.json`
  - `../src/recovery/platformio.ini`
  - `../src/recovery/src/erase_r503.cpp`
  - `../tatus --short`
- From `release/`, `src/1.0.0/apps/` maps to the maintained `release/src/1.0.0/apps/` and must be preserved. Its local package-lock files are untracked; inspect before deciding whether to add them for reproducible dependency installs.
- Root `../apps/` only had the two old package-lock files according to the status output; it is obsolete and should be removed locally after inspection.
- Root `../src/recovery/` is the old destructive recovery utility and should be removed locally after confirming no required files remain. Never commit or run it.
- `../tatus --short` appears to be an accidental file; inspect and remove if confirmed accidental.
- Do not use `git clean -fd` blindly. Assistant cannot directly modify the user's Windows working directory; give exact PowerShell steps and ask for output when local cleanup needs verification.

### Documentation and safety
- Root README is the repository entry point.
- Current operational docs: `docs/development.md`, `docs/hardware-baseline.md`, `docs/project-status.md`, `docs/test-history.md`.
- P8 stage index and current test: `tests/P8-Data-Communication/README.md` and `tests/P8-Data-Communication/P8.8-two-finger-batch-enrollment/README.md`.- API is unauthenticated and loopback-only; never expose to LAN/public.
- Never show raw biometric templates, Base64 payloads or SQL `template_data`.
- No persistent fingerprint operations without explicit authorization.
- Do not change root/release `default_envs = p6` without explicit release approval.

## 14. P8.8 OLED bitmap assets — integration status (15 Dec 2026)

- User added OLED artwork under `release/src/1.0.0/src/assets/oled/`.
- Original assets retained: `boot_logo.h` (128x64), `icon_start.h`, `place_finger.h`, `remove_finger.h`, `icon_success.h`, `icon_warning.h`, and `icon_failed.h` (each 32x32).
- Artwork is monochrome 1-bit Adafruit_GFX bitmap data stored in `PROGMEM`.
- Added consolidated include `release/src/1.0.0/src/assets/oled/p8_oled_assets.h` containing the original bitmap arrays with internal linkage and unique names. This avoids duplicate `epd_bitmap_allArray_LEN` / `epd_bitmap_allArray` helper declarations emitted by the image-export tool when multiple headers are included in one translation unit.
- Integrated the consolidated header into `release/src/1.0.0/src/data-communication/p8_main.cpp`.
- OLED boot splash: `epd_bitmap_boot_logo`, displayed for 1.2 seconds after OLED initialization.
- Enrollment status icon mapping at (48, 2), 32x32:
  - `started` → `epd_bitmap_start`
  - `prompt_first` / `prompt_second` → `epd_bitmap_place_finger`
  - `lift_first` / `remove_second` → `epd_bitmap_remove_finger`
  - `success` → `epd_bitmap_success`
  - `finger_not_match` → `epd_bitmap_warn`
  - `failed` → `epd_bitmap_failed`
- Updated `src/assets/oled/README.md` with asset inventory, dimensions, mapping, and integration notes.
- Relevant commits on `main`: `bd1b8f2` (consolidated assets), `3da5228` (P8.8 OLED integration), `6188154` (OLED asset documentation).
- This change is intended to affect OLED presentation only; P8.8 USB protocol, R503 enrollment flow, database persistence, and temporary-template cleanup were not intentionally changed.
- **Verification status:** GitHub Actions workflow runs were not found for the latest documentation commit at time of inspection. Do not claim compilation or hardware display verification. Require a fresh P8 build and user-run physical OLED verification before treating the visual integration as validated.


## 2026-12-15 — Named 1.0.0 release build environment

- User considers the current P8.8 workflow stable and ready to enter release verification, and requested the final build codename/environment to be `1.0.0` so the local command is `pio run -e 1.0.0`.
- Added `[env:1.0.0]` to `release/src/1.0.0/platformio.ini`, using the same libraries and source filter as `[env:p8]` (P7 support modules plus `src/data-communication/`, excluding P7 entry point/protocol handler duplicates).
- Retained `[env:p8]` as a development/regression alias. Did not change root `platformio.ini` or either `default_envs = p6` setting.
- Updated GitHub Actions `.github/workflows/release-1.0.0-build.yml` to build with `pio run -d release/src/1.0.0 -e 1.0.0` and stage `release/src/1.0.0/.pio/build/1.0.0/firmware.bin`.
- Updated README, release README, development/status/test-history docs and release build record to use the named environment.
- Release command from workspace: `cd release/src/1.0.0; pio run -e 1.0.0`.
- Important distinction: naming the environment is not the same as publishing a Git tag or confirming a release binary. CI must pass for the new environment; OLED asset integration must be build-verified, and the user still performs physical regression/upload. Do not upload firmware without fresh explicit authorization.


### Correction — PlatformIO environment naming constraint

- A CI run tested `[env:1.0.0]` and failed immediately with `InvalidEnvNameError`: PlatformIO environment names may contain only alphanumeric characters, underscore and hyphen; dots are not allowed.
- Therefore the actual valid PlatformIO environment is `[env:1_0_0]`, while the product/release version remains `1.0.0`.
- Correct build command from `release/src/1.0.0/`: `pio run -e 1_0_0`.
- GitHub Actions must build and stage from `.pio/build/1_0_0/`. Do not document or attempt `pio run -e 1.0.0` again.
- The first attempt's CI run failed only at PlatformIO environment-name validation; React dashboard and Node API jobs passed. A fresh CI run is required after this correction.


### 2026-12-15 — Release binary archive policy

- User asked whether the final `.bin` should be stored under `release/build/1.0.0/`; confirmed this is the intended release archive location.
- Local PlatformIO output is `release/src/1.0.0/.pio/build/1_0_0/firmware.bin`.
- Release artifact filename: `ATOMIC-ENROLLMENT-DEVICE-1.0.0.bin`.
- Local copy should be made only after successful build; generate SHA-256 and record source Git commit.
- GitHub Actions stages the `.bin`, `.sha256`, and `BUILD-METADATA.txt` under `release/build/1.0.0/` on the runner and uploads them as artifact `ATOMIC-ENROLLMENT-DEVICE-1.0.0`. This is not the same as committing generated binaries to Git; avoid committing build outputs unless explicitly requested.
- PlatformIO environment is `1_0_0`; release/product version remains `1.0.0`.
