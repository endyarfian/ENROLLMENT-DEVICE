# P7.1 — Source & Module Architecture Audit

## Objective
Audit the copied P7 source tree, module boundaries, build inclusion, duplicate entry points, and dependencies without changing runtime behavior.

## Checklist
- [ ] Confirm only one `setup()` and `loop()` are compiled in P7.
- [ ] Confirm P7 source filter excludes P6 source and historical test programs.
- [ ] Confirm shared headers resolve from `include/`.
- [ ] Check all module includes and relative paths.
- [ ] Identify legacy files and document why they remain.
- [ ] Confirm P6 source remains unchanged.

## Result
Status: NOT RUN.

Record source references, findings, fixes, and build evidence here. Do not claim PASS until all checklist items are reviewed.
