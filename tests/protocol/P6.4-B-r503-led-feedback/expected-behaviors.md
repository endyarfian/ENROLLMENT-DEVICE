# P6.4-B Expected Behaviors

- Startup with a ready R503: gradual blue fade-in starts.
- Idle color order repeats: blue -> purple -> red -> purple -> blue.
- Each color fades out before the next color fades in; this is a soft
  fade-through-dark approximation, not a continuous RGB crossfade.
- Finger presence: LED becomes steady blue.
- Successful ENROLL_PREPARE / ENROLL_CAPTURE_FIRST / ENROLL_CAPTURE_SECOND /
  ENROLL_COMMIT response: two blue flashes.
- Error response to an enrollment command: two red flashes.
- ENROLL_CANCEL response: two red flashes.
- After transient feedback: steady blue if a finger remains present; otherwise
  restart the idle sequence at blue.
- LED feedback must not change template count or slot occupancy.
- Confirm the actual fade duration and color behavior on the physical R503.
