# P6.4-B — R503 LED Feedback

## Purpose

Verify the R503's built-in bi-color Aura LED feedback while exercising the
P6 protocol. This milestone is visual feedback only and must not modify
persistent fingerprint templates.

## Expected behavior

| Device state/result | R503 LED behavior |
|---|---|
| Idle, no finger present | Breathing blue, then breathing red; alternate every 5 seconds |
| Finger detected | Solid blue |
| Successful enrollment command/capture | Two blue flashes |
| Failed enrollment command/capture | Two red flashes |
| ENROLL_CANCEL response | Two red flashes |
| End of transient feedback, finger still present | Return to solid blue |
| End of transient feedback, no finger present | Resume alternating idle breathing |

The implementation uses the R503 Aura LED instruction (0x35) through
Adafruit_Fingerprint::LEDcontrol(control, speed, color, count). The standard
R503 bi-color ring supports red, blue, and purple. The implementation uses
only red and blue.

## Hardware test procedure

1. Upload the P6 firmware with this module enabled.
2. Open USB CDC Serial Monitor at 115200 baud.
3. After hardware initialization, observe idle breathing blue/red alternation.
4. Touch the sensor and verify steady blue.
5. Run ENROLL_PREPARE and capture commands; successful responses should trigger
   two blue flashes.
6. Trigger a safe rejected enrollment command, such as capture without a
   prepared session; verify two red flashes.
7. Run ENROLL_CANCEL; verify two red flashes.
8. Remove the finger and verify idle breathing resumes.

## Safety

- LED commands use the sensor UART but do not access the template database.
- Do not run ENROLL_COMMIT as part of this LED-only test.
- Do not delete templates or clear the database.
- Preserve occupied slots 1 and 2; slot 3 must remain empty.
- Verify template count remains 2 after the test.

## Notes

The LED pattern timing is controlled by the sensor. The firmware alternates
the idle breathing color every 5 seconds and uses two flashes for transient
success/failure indications. If the module rejects Aura LED control, verify
the exact R503 hardware variant and firmware before changing the protocol.
