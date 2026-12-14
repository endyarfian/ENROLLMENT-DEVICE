# P6.4-B — R503 LED Feedback

## Purpose

Verify R503 Aura LED feedback while exercising the P6 protocol. This milestone
is visual feedback only and must not modify persistent fingerprint templates.

## Idle behavior — BI-color profile

The target visual curve is a gradual blue/red mix:

| Step | Target blue | Target red | BI-color approximation |
|---:|---:|---:|---|
| 1 | 100% | 0% | Blue |
| 2 | 80% | 20% | Blue |
| 3 | 60% | 40% | Purple |
| 4 | 50% | 50% | Purple |
| 5 | 40% | 60% | Purple |
| 6 | 20% | 80% | Red |
| 7 | 0% | 100% | Red |
| 8 | 20% | 80% | Red |
| 9 | 40% | 60% | Purple |
| 10 | 50% | 50% | Purple |
| 11 | 60% | 40% | Purple |
| 12 | 80% | 20% | Blue |
| Repeat | 100% | 0% | Blue |

The standard BI-color Aura command selects discrete color indices; it does not
set independent red and blue intensity percentages. The firmware therefore
approximates the requested curve using BLUE, PURPLE, and RED. The ratio values
above describe the desired visual curve, not measured electrical LED output.

The sensor runs its breathing effect at each selected color. Firmware advances
one sequence step every 5 seconds. The actual breathing speed and visual blend
are controlled by the sensor and must be checked on the physical module.

## Other LED states

| Device state/result | R503 LED behavior |
|---|---|
| Finger detected | Solid blue |
| Successful enrollment command/capture | Two blue flashes |
| Failed enrollment command/capture | Two red flashes |
| ENROLL_CANCEL response | Two red flashes |
| Transient feedback ends, finger still present | Return to solid blue |
| Transient feedback ends, no finger present | Restart idle sequence at blue |

## Hardware test procedure

1. Pull the latest main branch and build/upload environment p6.
2. Observe at least one complete idle cycle (approximately 60 seconds).
3. Confirm the BI-color sensor shows blue-dominant, purple, and red-dominant
   phases in the documented order, without an intentional all-off transition.
4. Touch the sensor and verify solid blue.
5. Remove the finger and verify the idle sequence restarts at blue.
6. Run ENROLL_PREPARE and successful capture commands; verify two blue flashes.
7. Trigger a safe rejected enrollment command (capture without preparation);
   verify two red flashes.
8. Run ENROLL_CANCEL; verify two red flashes.

## Safety

- LED commands do not read, create, store, load, search, or delete templates.
- Do not run ENROLL_COMMIT as part of this LED-only test.
- Do not delete templates or clear the database.
- Preserve occupied slots 1 and 2; slot 3 must remain empty.
- Verify template count remains 2 after testing.

## RGB model

The RGB sensor model is not configured by this BI-color profile. A separate
RGB profile may later implement the same target percentage curve if its
documented LED command supports independent channel intensity control.
Do not assume that the standard R503 Aura command provides RGB mixing.
