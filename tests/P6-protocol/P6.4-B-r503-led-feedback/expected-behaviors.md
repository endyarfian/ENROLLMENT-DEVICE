# P6.4-B Expected Behaviors — BI-color profile

- Idle repeats the target curve:
  100/0 -> 80/20 -> 60/40 -> 50/50 -> 40/60 -> 20/80 -> 0/100
  -> 20/80 -> 40/60 -> 50/50 -> 60/40 -> 80/20 -> repeat.
- BI-color approximation uses:
  BLUE -> BLUE -> PURPLE -> PURPLE -> PURPLE -> RED -> RED
  -> RED -> PURPLE -> PURPLE -> PURPLE -> BLUE -> repeat.
- Each sequence step is held for 5 seconds; sensor breathing controls the
  visual fade. No intentional all-off transition is commanded between colors.
- Finger presence: steady blue.
- Successful enrollment command/capture: two blue flashes.
- Failed enrollment command/capture: two red flashes.
- ENROLL_CANCEL: two red flashes.
- After transient feedback: steady blue if a finger remains present; otherwise
  restart idle sequence at blue.
- LED behavior must not change template count or slot occupancy.
- Confirm actual colors, transition appearance, and timing on physical hardware.
