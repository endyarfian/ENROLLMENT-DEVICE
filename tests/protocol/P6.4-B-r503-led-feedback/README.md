# P6.4-B — R503 LED Feedback

## Purpose

Verify the R503 Aura LED feedback while exercising the P6 protocol. This
milestone is visual feedback only and must not modify persistent templates.

## Idle color sequence

The standard R503 Aura LED exposes discrete red, blue, and purple color
indices. Idle uses this repeating order:

**Blue -> Purple -> Red -> Purple -> Blue -> ...**

Each color uses the sensor's gradual-on effect, followed by gradual-off before
the next color is gradually turned on. This creates a soft fade-through-dark
transition. It is not a true continuous RGB crossfade: the standard Aura
command selects one discrete color index at a time and does not expose
independent RGB/PWM channels.

The firmware schedules each gradual phase using a 5-second interval. Actual
fade timing is controlled by the sensor firmware and must be confirmed on the
physical module.

## Expected behavior

| Device state/result | R503 LED behavior |
|---|---|
| Idle, no finger present | Gradual blue -> purple -> red -> purple -> blue loop |
| Finger detected | Solid blue |
| Successful enrollment command/capture | Two blue flashes |
| Failed enrollment command/capture | Two red flashes |
| ENROLL_CANCEL response | Two red flashes |
| End of transient feedback, finger still present | Return to solid blue |
| End of transient feedback, no finger present | Restart idle sequence at blue |

## Hardware test procedure

1. Upload the P6 firmware with this module enabled.
2. Open USB CDC Serial Monitor at 115200 baud.
3. Observe the idle sequence for at least one complete blue-purple-red-purple cycle.
4. Touch the sensor and verify steady blue.
5. Run ENROLL_PREPARE and capture commands; successful responses should trigger
   two blue flashes.
6. Trigger a safe rejected enrollment command, such as capture without a
   prepared session; verify two red flashes.
7. Run ENROLL_CANCEL; verify two red flashes.
8. Remove the finger and verify the idle sequence restarts at blue.

## Safety

- LED commands use the sensor UART but do not access the template database.
- Do not run ENROLL_COMMIT as part of this LED-only test.
- Do not delete templates or clear the database.
- Preserve occupied slots 1 and 2; slot 3 must remain empty.
- Verify template count remains 2 after the test.

## Notes

The Aura LED command is instruction 0x35. Standard R503 documentation lists
breathing, flashing, always-on, always-off, gradual-on, and gradual-off modes,
with red, blue, and purple color indices. Verify actual support and timing on
the user's module before treating the effect as a hardware pass.
