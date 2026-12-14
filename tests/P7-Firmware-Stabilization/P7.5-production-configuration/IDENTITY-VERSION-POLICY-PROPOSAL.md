# P7.5 — Production Identity & Firmware Version Policy Proposal

**Status:** Proposal only — not approved for implementation.
**Scope:** Production identity lifecycle and firmware release metadata for Enrolment Device 1.0.
**Compatibility rule:** Keep P6/P7 runtime behavior unchanged, keep `default_envs = p6`, and retain `device_id: null` / `1.0.0-dev` until the policy is explicitly approved.

## 1. Current verified state

Static inspection of `src/protocol/protocol_handler.cpp` and `src/firmware-stabilization/protocol_handler.cpp` confirms:

- `device_type = ATOMIC_ENROLLMENT_DEVICE`
- `hardware = ESP32-C3`
- `protocol_version = 1.0`
- `firmware_version = 1.0.0-dev` (compile-time constant)
- `device_id = null` (currently hard-coded)

Both P6 and P7 currently report the same development identity. This proposal does not change either implementation.

## 2. Device identity recommendation

### 2.1 Identity authority

**Recommendation:** The A.T.O.M. backend/dashboard is the authority that allocates the permanent logical `device_id`. The device must not invent a fleet identity from its MAC address, chip ID, serial number, or a random value generated on every boot.

Use an opaque server-generated identifier (UUID or an equivalent collision-resistant identifier). The backend should enforce uniqueness and retain the mapping between the logical device record and its hardware lifecycle.

### 2.2 Provisioning lifecycle

Proposed lifecycle:

1. A new device boots unprovisioned and reports `device_id: null`.
2. An authorized administrator starts device registration in the dashboard while the computer is physically connected to the device over USB.
3. The backend allocates a unique logical device ID and creates a pending registration record.
4. A dedicated provisioning exchange transfers the assigned ID to the device. The exchange must be authenticated/authorized; a plain HELLO or physical USB presence alone must not be treated as proof that a dashboard user is authorized.
5. The device validates and stores the ID persistently (ESP32 NVS), then returns the stored ID in HELLO and GET_INFO.
6. The dashboard confirms registration by reading the ID back and matching it to the pending backend record.

This is a design proposal, not an existing protocol capability. The current protocol has no approved provisioning command or authenticated provisioning-token mechanism.

### 2.3 Immutability and replacement

- A provisioned `device_id` is stable across reboot, firmware update, and ordinary configuration reset.
- Ordinary reset/recovery must not erase the identity.
- Re-provisioning an already provisioned device must be rejected by default.
- Reassignment requires an explicit administrative recovery workflow, audit trail, and backend authorization.
- Replacing the ESP32-C3 board is a new hardware lifecycle: allocate a new logical device ID unless the backend explicitly models a controlled hardware replacement while preserving the logical asset identity.
- The backend must prevent one active logical device ID from being accepted simultaneously by two physical devices.

### 2.4 Open implementation decisions

Before firmware work, decide:
- Whether the backend device record represents a physical controller or a logical enrollment terminal.
- The exact ID format and length.
- The provisioning authentication mechanism (for example, a backend-signed, short-lived provisioning payload verified by a public key embedded in firmware).
- Whether recovery can rebind a replacement board, and who may approve it.
- How a device is marked revoked/lost and prevented from registering again.

## 3. Firmware version and build metadata recommendation

**Recommendation:** Use Semantic Versioning for the firmware release version, independently of the protocol version.

- Development: `1.0.0-dev`
- Release candidate: `1.0.0-rc.1`, then `1.0.0-rc.2` as needed
- Production: `1.0.0`
- Compatible fixes/features increment PATCH/MINOR; incompatible firmware API/product changes increment MAJOR according to the project's release policy.
- Keep `protocol_version = 1.0` separate. A firmware release does not automatically imply a protocol version change.

Expose separate metadata fields where useful:
- `firmware_version`: SemVer string, e.g. `1.0.0-rc.1`
- `build_id`: short Git commit SHA, or an explicit `unknown`/empty value when unavailable
- Optional `build_channel`: `development`, `release-candidate`, or `production`

Avoid using wall-clock build timestamps as the only build identity; they make otherwise identical builds differ and do not identify source. A commit SHA is a better traceability value. Do not label a build production merely because it compiles.

### Suggested release gates

1. Source commit is tagged with the exact SemVer release tag.
2. P6 and P7 build results are recorded against that commit.
3. Firmware artifact hash is recorded.
4. Hardware regression is complete for the release candidate.
5. Identity/provisioning behavior is tested without changing or erasing existing fingerprint templates.
6. Release approval is explicit; only then may the default environment or production version be changed.

## 4. Backward compatibility

- Existing development devices with `device_id: null` remain valid for local development and testing.
- Host clients must tolerate `device_id: null` until registration is complete.
- HELLO/GET_INFO field additions such as `build_id` should be optional for older clients.
- Do not silently change the existing protocol version solely to add firmware metadata; assess protocol compatibility first.

## 5. Explicit non-goals

This proposal does not:
- Change firmware source, protocol handlers, NVS layout, or PlatformIO configuration.
- Add provisioning commands.
- Assign a production device ID.
- Change `1.0.0-dev`.
- Change `default_envs = p6`.
- Upload firmware or run persistent fingerprint operations.

## 6. Approval checklist

- [ ] Approve backend-issued permanent device ID.
- [ ] Approve device-vs-logical-asset identity model.
- [ ] Approve provisioning authorization mechanism.
- [ ] Approve NVS persistence and re-provisioning/replacement rules.
- [ ] Approve SemVer release policy.
- [ ] Approve build metadata fields and source.
- [ ] Approve implementation scope before firmware changes.
