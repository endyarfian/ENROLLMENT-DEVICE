# P7.3 — Enrollment State & Recovery Audit

## Objective

Review enrollment transaction state, reset paths, invalid command sequences, cancellation, and recovery behavior.

## Safety constraints

- Preserve R503 templates in slots 1 and 2.
- Do not run ENROLL_COMMIT, template overwrite, delete, or database-clear commands during audit without explicit authorization.
- Use volatile-only preparation/capture/cancel paths where possible.
- Read-only template inspection is permitted.

## Audit result

**Static source audit complete; one HIGH finding corrected; build and hardware verification pending.**

See [AUDIT-REPORT.md](./AUDIT-REPORT.md) for state inventory, findings, recovery paths, and evidence.

Key correction: a successful second image capture now consumes the required finger-removal transition before image conversion. If conversion fails, the operator must remove and re-place the finger before retrying.

## Remaining work

- Verify the correction with pio run -e p7 and pio run -e p6.
- Confirm the failed-second-conversion recovery sequence on hardware only after explicit upload authorization.
- Confirm the model-creation failure recovery path through CANCEL + PREPARE without committing a template.
- Resolve the R503 capacity boundary finding carried from P7.1 using library/documentation evidence, not persistent sensor writes.
- Keep ENROLL_COMMIT out of all tests unless separately authorized.

## Safety

No firmware upload or persistent fingerprint operation was performed during this audit. Preserve slots 1 and 2.
