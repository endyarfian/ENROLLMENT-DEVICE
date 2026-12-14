# P6.4-B Expected Behaviors

- Startup with a ready R503: idle blue breathing begins.
- After 5 seconds without a finger: idle breathing changes to red.
- After another 5 seconds without a finger: idle breathing changes to blue.
- Finger presence: LED becomes steady blue.
- Successful ENROLL_PREPARE / ENROLL_CAPTURE_FIRST / ENROLL_CAPTURE_SECOND /
  ENROLL_COMMIT response: two blue flashes.
- Error response to an enrollment command: two red flashes.
- ENROLL_CANCEL response: two red flashes.
- After transient feedback: steady blue if a finger remains present; otherwise
  resume alternating idle breathing.
- LED feedback must not change template count or slot occupancy.
