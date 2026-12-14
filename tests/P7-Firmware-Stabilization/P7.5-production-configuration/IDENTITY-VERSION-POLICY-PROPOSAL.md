# P7.5 — Production Identity & Firmware Version Policy Proposal

**Status:** Refined recommendation — awaiting explicit policy approval; not approved for implementation.
**Scope:** Production identity lifecycle and firmware release metadata for Enrolment Device 1.0.
**Compatibility rule:** Keep P6/P7 runtime behavior unchanged, keep `default_envs = p6`, and retain `device_id: null` / `1.0.0-dev` until the policy is explicitly approved.

## 1. Current verified state

Static inspection of the P7 source confirms:

- `device_type = ATOMIC_ENROLLMENT_DEVICE`
- `hardware = ESP32-C3`
- `protocol_version = 1.0`
- `firmware_version = 1.0.0-dev` (development identity)
- `device_id = null` (currently unprovisioned)

Both P6 and P7 currently report the development identity. This proposal does not change either implementation.

## 2. Device identity — recommended decision

### 2.1 Separate hardware identity from fleet/business identity

Use two distinct concepts in the backend:

1. **enrollment_device_id** — permanent opaque identity for one physical ESP32-C3 controller/device instance. This is the value provisioned into firmware and returned as protocol `device_id`.
2. **enrollment_terminal_id** (or another backend-owned asset ID) — optional logical terminal/station record. It may represent a desk, workshop station, or business role and can survive replacement of the physical controller.

The firmware `device_id` must identify the physical controller lifecycle, not an operator, fingerprint slot, excavator, fleet asset, or reusable workstation name. This avoids silently transferring a hardware identity when a board is replaced.

### 2.2 ID authority and format

**Recommendation:** The A.T.O.M. backend/dashboard is the sole authority that allocates `device_id`.

- Use a backend-generated UUIDv4 (36-character canonical string) or an equivalently collision-resistant opaque ID.
- Do not encode personal information, fleet assignment, operator identity, or location in the ID.
- Do not derive the logical ID from MAC address, chip ID, serial number, or a random value generated independently by firmware.
- The backend must enforce uniqueness and retain an auditable record linking the logical device record to its physical lifecycle.

The ESP32 hardware MAC/chip identity may be collected as diagnostic evidence during registration if needed, but it is not the protocol `device_id` and must not be treated as a secret or authentication credential.

### 2.3 Provisioning workflow

Recommended first-provisioning lifecycle:

1. A new device boots unprovisioned and reports `device_id: null`.
2. An administrator signs in to the dashboard with a role authorized to register enrollment devices.
3. The computer is physically connected to the device over USB; the Host Test Client/dashboard opens the protocol session.
4. The device exposes a fresh, single-use provisioning challenge (nonce). The challenge is bound to the current session and expires quickly.
5. The backend allocates the UUID and creates a pending registration record.
6. After checking the administrator's authorization, the backend creates a short-lived signed provisioning payload containing at least the device ID, challenge, issue/expiry information, and payload schema version.
7. Firmware verifies the backend signature using a public verification key embedded in firmware, verifies the challenge and expiry, and rejects replay or mismatched payloads.
8. Firmware stores the ID in NVS and reads it back for verification. HELLO and GET_INFO then return the stored ID.
9. The dashboard reads the ID back and confirms the pending registration. The backend marks the device registered only after the read-back matches.

**Security boundary:** Physical USB connection and HELLO establish transport/session readiness only; they do not authorize provisioning. Dashboard authentication/authorization and device-side signature verification are both required. A public key embedded in firmware is not a secret. The backend signing private key must remain server-side and must never be placed in firmware or the browser.

The exact signature algorithm/library and key-rotation strategy must be selected and reviewed before implementation. Do not improvise a cryptographic protocol in the firmware patch.

### 2.4 Persistence, immutability, recovery, and replacement

- Store the provisioned ID in ESP32 NVS using a versioned record and validate it on boot.
- A normal reboot, firmware update, or ordinary configuration reset must preserve the ID.
- NVS is persistent storage, not by itself a security boundary against physical re-flashing or invasive access. Do not store backend signing secrets or long-lived administrator credentials there.
- Once provisioned, reject ordinary re-provisioning and attempts to overwrite the ID.
- A lost/corrupt identity must fail closed: report an explicit unprovisioned/identity-error state rather than silently generating a replacement ID.
- Recovery/rebinding requires an explicit backend-admin workflow, audit record, and signed one-time authorization. Define whether this is possible without physical service access before implementation.
- Replacing the ESP32-C3 board creates a new physical device identity. If the logical workstation is retained, link the new `enrollment_device_id` to the existing `enrollment_terminal_id` in the backend.
- The backend must revoke the old physical device record and prevent two active physical devices from claiming the same ID.

### 2.5 Decisions still requiring owner approval

- Approve the physical-controller vs logical-terminal separation.
- Approve UUIDv4 as the protocol device-ID format.
- Approve backend/dashboard as the only ID authority.
- Approve signed, challenge-bound, short-lived provisioning as the authorization model.
- Approve NVS persistence and the fail-closed/replacement rules.
- Select the signature algorithm, key rotation, and recovery/service procedure after security review.

## 3. Firmware version and build metadata — recommended decision

### 3.1 Version scheme

Use Semantic Versioning for the firmware release version, independently of the protocol version.

| Build stage | Example `firmware_version` | Meaning |
|---|---|---|
| Development | `1.0.0-dev` | Active development; not a release |
| Release candidate | `1.0.0-rc.1` | Candidate under validation |
| Production | `1.0.0` | Explicitly approved production release |

Increment MAJOR for incompatible product/firmware behavior, MINOR for backward-compatible functionality, and PATCH for backward-compatible fixes. The project owner must approve the exact release number before tagging. A compile success alone never promotes a build to release.

Keep `protocol_version = 1.0` independent. Change the protocol version only when protocol compatibility policy requires it, not merely because firmware version changes.

### 3.2 Build traceability fields

Recommended metadata:

- `firmware_version`: SemVer string, e.g. `1.0.0-rc.1`.
- `build_id`: full or short Git commit SHA embedded at build time; use an explicit `unknown` value if the source revision cannot be determined.
- `build_channel`: `development`, `release-candidate`, or `production`.

The commit SHA identifies source better than a wall-clock timestamp. A timestamp may be recorded as supplemental diagnostics but must not be the only build identifier. A dirty working tree should be reported or rejected for release builds so the binary can be traced to a committed source tree.

Adding fields to HELLO/GET_INFO should be backward-compatible and optional for older host clients. Do not change protocol version solely to add optional metadata; assess actual compatibility first.

### 3.3 Release gates

1. Source is committed and tagged with the exact approved SemVer version.
2. Release build metadata embeds the matching commit SHA and channel.
3. P6 and P7 build results are recorded against the exact commit; P7 remains the candidate target until separately approved.
4. Firmware artifact SHA-256 and file size are recorded.
5. Hardware regression is complete against the exact candidate binary.
6. Provisioning is tested with authorized and unauthorized cases, replay/mismatch/expiry cases, and identity read-back.
7. Existing fingerprint templates are preserved during provisioning tests.
8. Release approval is explicit; only then may production version/channel be used or `default_envs` be changed.

## 4. Backward compatibility

- Existing development devices with `device_id: null` remain valid for local development and testing.
- Host clients must tolerate `device_id: null` until registration is complete.
- New `build_id` and `build_channel` fields should be optional for older clients.
- Do not silently change the existing protocol version solely to add firmware metadata; assess protocol compatibility first.
- Do not make P7 the default environment until P7 release approval is complete.

## 5. Explicit non-goals

This proposal does not:
- Change firmware source, protocol handlers, NVS layout, or PlatformIO configuration.
- Add provisioning commands or cryptographic dependencies.
- Assign a production device ID.
- Change `1.0.0-dev`.
- Change `default_envs = p6`.
- Upload firmware or run persistent fingerprint operations.

## 6. Approval checklist

- [ ] Approve separate physical `enrollment_device_id` and logical `enrollment_terminal_id`.
- [ ] Approve backend-issued UUIDv4 device ID.
- [ ] Approve administrator-authorized, signed, challenge-bound provisioning.
- [ ] Approve NVS persistence, immutable-by-default behavior, and fail-closed recovery.
- [ ] Approve board-replacement and revocation rules.
- [ ] Approve SemVer policy and version increment rules.
- [ ] Approve `build_id` (Git SHA) and `build_channel` metadata.
- [ ] Approve implementation scope before firmware changes.
