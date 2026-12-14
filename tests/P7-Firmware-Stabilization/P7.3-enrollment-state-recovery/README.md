# P7.3 — Enrollment State & Recovery Audit

## Objective
Review enrollment transaction state, reset paths, invalid command sequences, cancellation, and recovery behavior.

## Safety constraints
- Preserve R503 templates in slots 1 and 2.
- Do not run `ENROLL_COMMIT`, template overwrite, delete, or database-clear commands during audit without explicit authorization.
- Use volatile-only preparation/capture/cancel paths where possible.
- Read-only template inspection is permitted.

## Checklist
- [ ] Enumerate all enrollment states and transitions.
- [ ] Verify reset behavior after cancel, failed capture, malformed input, and session loss.
- [ ] Verify no stale capture buffers can be reused by a new transaction.
- [ ] Review commit preconditions statically; do not invoke persistent commit during this phase.
- [ ] Record recovery limitations.

## Result
Status: NOT RUN.
