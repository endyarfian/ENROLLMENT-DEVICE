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
│   ├── json_line_transport.h
│   └── json_line_transport.cpp
├── P6.1-B-handshake-status/
│   ├── session_manager.h
│   └── session_manager.cpp
├── P6.1-C-events/
│   ├── device_event_manager.h
│   └── device_event_manager.cpp
├── P6.2-A-template-count/
│   ├── template_count_service.h
│   └── template_count_service.cpp
├── P6.2-B-template-slot/
│   ├── template_slot_service.h
│   └── template_slot_service.cpp
└── P6.2-C-slot-allocation/
    ├── slot_allocation_service.h
    └── slot_allocation_service.cpp
```

## Responsibility by milestone

| Module | Responsibility |
|---|---|
| P6.1-A JSON Lines | USB CDC line framing, LF/CRLF handling, 1024-byte limit, overlong-line recovery |
| P6.1-B Handshake & Status | Validate successful HELLO response before opening the protocol session |
| P6.1-C Events | DEVICE_READY / DEVICE_WARNING and edge-triggered finger presence events |
| P6.2-A Template Count | Read-only R503 template count query |
| P6.2-B Template Slot | Read-only R503 template index table inspection using instruction 0x1F |
| P6.2-C Slot Allocation | Read-only scan for the first available slot, bounded by sensor-reported capacity |
| Common protocol handler | Validate JSON command envelopes and create command responses |
| p6_main.cpp | Hardware initialization and coordination; the only P6 firmware entry point |

## Build

```powershell
pio run -e p6
pio run -e p6 -t upload
```

The P6 PlatformIO source filter includes src/protocol/ recursively. Do not add
another setup() or loop() in a milestone module. Add reusable classes or
functions and call them from p6_main.cpp.

## Safety boundary

P6.2-A reads only the template count. P6.2-B reads only the R503 template index
bitmap (slot occupancy metadata). P6.2-C reads sensor parameters and index
bitmap pages to identify a candidate empty slot. These stages do not upload or
download fingerprint template contents, create, search, load, store, overwrite,
or delete templates. A candidate slot is not reserved; a future write stage
must re-check occupancy immediately before storing.
