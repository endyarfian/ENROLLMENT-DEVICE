# P7.5 — Production Configuration & Device Identity

**Status:** Static audit complete; policy proposal refined and awaiting explicit owner approval. No firmware implementation has been authorized or performed.

See [AUDIT-REPORT.md](./AUDIT-REPORT.md) for findings and [IDENTITY-VERSION-POLICY-PROPOSAL.md](./IDENTITY-VERSION-POLICY-PROPOSAL.md) for the recommended identity lifecycle, provisioning authorization, persistence/replacement rules, SemVer policy, build metadata, and release gates.

## Key findings

- Current firmware identity remains `1.0.0-dev`, device ID `null`, hardware `ESP32-C3`, protocol `1.0`.
- Production identity must not be invented or silently derived from MAC/chip identity.
- Release version/build metadata policy is not yet approved.
- PlatformIO pins ESP32 platform 9.0.0, GFX 2.0.1, SSD1306 2.5.18, BusIO 1.17.4, Fingerprint 2.1.4, and ArduinoJson 7.4.3. Arduino framework resolves as 4.0.0 through the pinned platform.
- Hardware pin/peripheral values remain the current baseline and require physical revision confirmation.

## Refined recommendations — awaiting approval

1. Keep the physical controller identity (`enrollment_device_id`, exposed as protocol `device_id`) separate from any logical workstation/terminal identity managed by the backend.
2. Let the A.T.O.M. backend allocate an opaque UUIDv4; do not use MAC/chip ID as the logical device ID.
3. Provision only through an administrator-authorized, short-lived, challenge-bound signed payload. USB/HELLO alone is not provisioning authorization.
4. Persist the assigned ID in NVS, immutable during ordinary operation, and fail closed on invalid/missing identity. Board replacement gets a new physical device ID; backend may link it to the same logical terminal.
5. Use SemVer independently from protocol version. Keep `1.0.0-dev` until an explicit release decision.
6. Add source-traceable `build_id` (Git commit SHA) and `build_channel` metadata as optional protocol fields after compatibility review.

The exact signature algorithm, key rotation, and recovery/service procedure remain security design decisions and must be reviewed before implementation.

## Verification evidence

After pulling the pinned configuration, the user ran:

```powershell
pio run -e p6
pio run -e p7
```

Both environments completed successfully on 2026-12-14. See [AUDIT-REPORT.md](./AUDIT-REPORT.md) for exact timings and resource use. This verifies the user's current PlatformIO installation, not an independent clean-machine build.

## Implementation and release gates

- Explicitly approve the policy checklist in [IDENTITY-VERSION-POLICY-PROPOSAL.md](./IDENTITY-VERSION-POLICY-PROPOSAL.md).
- Review the cryptographic provisioning design before selecting libraries or changing the protocol.
- Define NVS schema/migration and recovery behavior before firmware implementation.
- Keep `device_id: null`, `firmware_version = 1.0.0-dev`, and `default_envs = p6` until the relevant decisions and release gates are approved.
- No firmware upload or persistent fingerprint operation is authorized by this documentation update.
