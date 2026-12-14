# P6.4-A Source Audit

## Audited source

- src/protocol/p6_main.cpp
- src/protocol/P6.3-A-enrollment-preparation/enrollment_preparation_service.cpp
- src/protocol/P6.3-B-fingerprint-capture/fingerprint_capture_service.cpp
- src/protocol/P6.3-C-template-enrollment/template_enrollment_service.cpp
- src/protocol/P6.1-B-handshake-status/session_manager.cpp

## Findings

1. ENROLL_CANCEL clears the prepared flag and prepared slot in RAM and does
   not communicate with the sensor. It remains available when sensorReady is
   false. On a successful cancel response, p6_main also resets all capture
   flags.
2. ENROLL_PREPARE only marks a slot prepared after parameter and index-table
   reads succeed. A failed read returns SENSOR_READ_FAILED without setting the
   prepared state.
3. ENROLL_PREPARE while already prepared returns ENROLLMENT_ALREADY_PREPARED
   and preserves the existing session rather than clearing it.
4. Capture checks session, sensor readiness, prepared slot, duplicate state,
   first-image prerequisite, and finger-removal prerequisite before capture.
   Capture flags are advanced only after both getImage and image2Tz succeed.
5. HELLO activates the protocol session only after a matching successful
   response, then resets preparation and capture state.
6. ENROLL_COMMIT checks capture completion and target-slot occupancy before
   model creation. A createModel failure returns FINGERPRINTS_DO_NOT_MATCH
   with the sensor code and does not call storeModel.
7. A slot-index read failure before createModel returns SENSOR_READ_FAILED
   without a persistent write. A slot-index read failure after createModel
   also returns before storeModel. An occupied target is rejected before
   storeModel.
8. storeModel is the only persistent write in the audited enrollment flow.
   If storeModel returns an error, physical flash state cannot be assumed from
   the response alone; count and target-slot occupancy should be re-read.
9. On ENROLL_COMMIT failure, the current implementation retains the prepared
   session and capture flags. The operator must use ENROLL_CANCEL before
   starting a fresh capture sequence.

## Test limitations

- The physical lifecycle tests did not inject UART disconnection, index-table
  checksum failure, createModel mismatch, or storeModel flash failure.
- A storeModel failure test needs a controlled fault-injection setup and a
  post-failure slot/count verification. Do not simulate this by deliberately
  risking slots 1 or 2.
- A mismatched-finger ENROLL_COMMIT test can only be considered non-writing
  when createModel returns a mismatch code. It must never be followed by a
  blind retry of ENROLL_COMMIT.

## Conclusion

The audited lifecycle paths are consistent with the observed hardware tests.
The non-writing cancellation, preparation, and capture behavior is supported
by source inspection. Failure-injection paths remain unverified on hardware;
therefore, P6.4-A is considered PASS for the tested scenarios, not a claim
that every possible sensor or flash failure has been physically exercised.
