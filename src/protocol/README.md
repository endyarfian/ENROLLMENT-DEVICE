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
│   ├── enrollment_preparation_service.h
│   └── enrollment_preparation_service.cpp
├── P6.3-B-fingerprint-capture/
│   ├── fingerprint_capture_service.h
│   └── fingerprint_capture_service.cpp
└── P6.3-C-template-enrollment/
    ├── template_enrollment_service.h
    └── template_enrollment_service.cpp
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
| P6.3-B | Two image captures and image-to-feature conversion into volatile buffers; no model creation or template write |
| P6.3-C | Create a model from both buffers and store only into the re-verified prepared empty slot |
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
them into the sensor's volatile character buffers only. It does not create,
load, store, search, read, or delete a fingerprint template. A future store
operation must re-read the selected slot immediately before writing and reject
if it is occupied. Persistent template read/write/delete capabilities remain
disabled.
