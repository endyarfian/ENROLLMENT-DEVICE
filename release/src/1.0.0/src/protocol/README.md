# P6 Protocol Firmware Modules

The P6 firmware is organized by implementation milestone. Each milestone folder
contains the source module responsible for that capability. The top-level
p6_main.cpp is the single firmware entry point and coordinates the modules.

## Source layout

```text
src/protocol/
├── p6_main.cpp
├── protocol_types.h
├── protocol_handler.h
├── protocol_handler.cpp
├── P6.1-A-json-lines/
├── P6.1-B-handshake-status/
├── P6.1-C-events/
├── P6.2-A-template-count/
├── P6.2-B-template-slot/
├── P6.2-C-slot-allocation/
├── P6.3-A-enrollment-preparation/
├── P6.3-B-fingerprint-capture/
├── P6.3-C-template-enrollment/
└── P6.4-B-r503-led-feedback/
```

## Responsibility by milestone

| Module | Responsibility |
|---|---|
| P6.1-A | USB CDC JSON Lines transport and framing |
| P6.1-B | HELLO handshake and session validation |
| P6.1-C | Edge-triggered device and finger presence events |
| P6.2-A | Read-only R503 template count |
| P6.2-B | Read-only R503 template slot occupancy bitmap |
| P6.2-C | Read-only discovery of first available slot |
| P6.3-A | In-RAM enrollment preparation and cancellation; no biometric write |
| P6.3-B | Two image captures and feature conversion into volatile buffers |
| P6.3-C | Create a model from both buffers and store only into the re-verified prepared empty slot |
| P6.4-A | Cancellation lifecycle and consistent reset of volatile enrollment state |
| P6.4-B | R503 Aura LED feedback for idle, touch, success, failure, and cancellation |
| Common handler | Validate protocol envelopes and handle common commands |
| p6_main.cpp | Hardware initialization and module coordination; sole setup()/loop() |

## Build

```powershell
pio run -e p6
pio run -e p6 -t upload
```

P6 PlatformIO source filter includes src/protocol/ recursively. Do not add
another setup() or loop() in milestone modules.

## Safety boundaries

P6.2-A through P6.2-C are read-only. P6.3-A selects the first empty slot and
holds its number in volatile RAM only. P6.3-B captures two images and converts
them into the sensor's volatile character buffers only. P6.3-C creates and
stores a model only after checking that the prepared target slot is empty.
P6.4-A changes only volatile enrollment state. It must never issue a template
write, overwrite, delete, or database-clear instruction. P6.4-B controls only
the R503 Aura LED through instruction 0x35 and must not access template data.
