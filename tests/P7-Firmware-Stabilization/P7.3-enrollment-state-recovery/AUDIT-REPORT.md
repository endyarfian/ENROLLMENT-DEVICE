# P7.3 — Enrollment State & Recovery Audit Report

**Scope:** Static source audit of the isolated P7 firmware tree. No firmware upload, sensor write, template commit, overwrite, delete, or database-clear operation was performed.

## Result

Static audit completed. One capture-state integrity defect was identified and corrected in commit 850a5159e9e08852dd8f4fe75a8942c7eb237dbf. Build verification of that correction and hardware regression remain pending.

## State inventory

| State | Meaning | Reset / transition |
|---|---|---|
| prepared / preparedSlot | Volatile target slot selected from the sensor index table | Successful cancel, disconnect, successful commit response, or explicit reset |
| firstImageCaptured | First image converted into character buffer 1 | Set after successful getImage() + image2Tz(1); cleared by cancel, new preparation, disconnect, or successful commit |
| secondImageCaptured | Second image converted into character buffer 2 | Set after successful getImage() + image2Tz(2); cleared by the same transaction reset paths |
| fingerRemovalObserved | A removal transition has occurred after first capture | Set by known no-finger observation after first capture; consumed by the next successful image capture |

These values are module-static RAM state, not persistent sensor templates.

## Findings

### P7.3-F01 — HIGH: second-capture conversion failure could bypass the remove/re-place requirement

**Before correction:** After the first image, the code required a finger-removal transition before ENROLL_CAPTURE_SECOND. However, if getImage() succeeded for the second image and image2Tz(2) failed, fingerRemovalObserved remained true. A retry could therefore attempt another capture without a fresh removal transition.

**Correction:** Commit 850a5159e9e08852dd8f4fe75a8942c7eb237dbf clears fingerRemovalObserved immediately after every successful getImage(), before image conversion. If conversion fails, a new remove/re-place cycle is required before retrying.

**Verification:** Source-level correction only. P7 build and hardware test are pending.

### P7.3-F02 — MEDIUM: model-creation failure requires transaction restart

If createModel() fails, both image-capture flags remain complete. The current protocol does not offer a recapture-in-place transition. Recovery is to issue ENROLL_CANCEL, then start a new ENROLL_PREPARE transaction and capture again. This avoids silently reusing the failed pair, but the host workflow should communicate this recovery path.

### P7.3-F03 — MEDIUM: ambiguous store failure requires read-only reconciliation

If storeModel() reports failure, the volatile prepared/capture state remains until cancel or disconnect. A subsequent commit attempt re-reads the target index bit before writing and rejects an occupied slot, preventing an overwrite. However, the firmware does not perform a post-store read-back after a reported successful write. Hardware verification should confirm the sensor's acknowledgement and index-table behavior; no persistent commit was run during this audit.

### P7.3-F04 — HIGH, carried from P7.1: R503 capacity boundary remains unresolved

Preparation scans candidate slots through finger.capacity, while other allocation logic and protocol bounds use different limits. The exact meaning of finger.capacity and valid highest slot must be confirmed against the installed Adafruit library and R503 behavior before changing these bounds. Do not probe this by writing templates.

## Recovery-path review

- Successful ENROLL_PREPARE resets capture state in the main dispatcher before the new transaction proceeds.
- Successful ENROLL_CANCEL clears preparation state in the service and capture state in the dispatcher. Cancellation is RAM-only and remains available when the sensor is unavailable.
- Failed image capture does not set the corresponding capture-complete flag.
- Failed image conversion does not set the corresponding capture-complete flag. The second-capture removal gate is now consumed as soon as image capture succeeds.
- USB disconnect deactivates the session and resets preparation, capture, and session-scoped finger events.
- A successful commit response clears volatile enrollment state. A lost connection is also handled by the disconnect reset path.
- Malformed or out-of-sequence capture commands are rejected before changing capture flags.
- ENROLL_COMMIT is a persistent operation (createModel() followed by storeModel()). It was inspected statically only and was not invoked.

## Safety and evidence

- No firmware was uploaded.
- No persistent fingerprint operation was executed.
- Existing templates in slots 1 and 2 were not accessed by any write/delete operation.
- P6 source remains unchanged.
- P7.3 is not hardware-verified and must not be marked release-ready based on this static audit.
