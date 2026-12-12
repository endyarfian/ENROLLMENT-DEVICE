# P1 — Read-only fingerprint capture test

## Purpose
Verify R503 image capture and conversion to a temporary feature buffer. This is not enrollment.

## Commands
- HELP: list diagnostic commands.
- INFO: peripheral initialization status.
- COUNT: read existing stored-template count.
- CAPTURE: call getImage(), then image2Tz(1).

## Procedure
1. Flash the firmware using PlatformIO.
2. Open serial monitor at 115200 baud.
3. Send INFO and confirm OLED/R503 status.
4. Send COUNT and record the current count.
5. Place a finger and send CAPTURE.
6. Lift the finger and repeat twice with the same finger.
7. Send COUNT again; the count must be unchanged.

## Expected output
    CAPTURE: Place finger on R503...
    IMAGE_CAPTURE: OK
    FEATURE_CONVERSION: OK
    P1_RESULT: PASS

## Non-destructive boundary
This firmware uses getImage(), image2Tz(1), verifyPassword() and getTemplateCount(). It does not call createModel(), storeModel(), deleteModel() or emptyDatabase(). Buffer 1 is temporary sensor RAM, not a persistent template.
