# P0 — Hardware bring-up

**Firmware:** `src/tests/P0/main.cpp` · **Build:** `pio run -e p0`

1. Build and upload; open USB Serial Monitor at 115200 baud.
2. Confirm OLED initializes and shows P0 screen.
3. Confirm `R503_UART: PASS` after sensor handshake.
4. Touch the sensor; confirm `WAKEUP_TOUCH: PASS` appears once per touch.
5. Leave untouched for **2 minutes**; confirm `OLED_SLEEP: PASS`.
6. Touch sensor after sleep; confirm OLED wakes and event is logged.
7. Send `INFO\n`; confirm USB CDC still accepts commands.

**PASS:** OLED, R503 handshake, touch interrupt, 2-minute sleep and touch wake all work. Record board/sensor labels and any resets.

No fingerprint template is created, searched, or deleted in P0.
