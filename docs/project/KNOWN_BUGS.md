# Known Bugs and Limitations

Record reproducible issues and preserve diagnostics. Do not turn unverified requirements into bug claims.

| ID | Issue / limitation | Evidence | Status |
| --- | --- | --- | --- |
| KB-001 | The local native test run is blocked when `gcc` or `g++` is unavailable. `project-check` reports `SKIPPED_NATIVE_TESTS`; all other local checks still run. The checkpoint script pushes a provisional feature-branch commit and waits for the exact-SHA native CI result. | `pio test -e native` requires a host compiler; `CHECKPOINTED` is recorded only after exact-commit CI success. | Open validation constraint. |
| KB-002 | The legacy requirements snapshot includes behaviors not established as implemented or accepted by the current working-state record. | `docs/REQUIREMENTS_SNAPSHOT.md` compared with migrated acceptance records. | Documentation scope warning; do not infer implementation. |
| KB-003 | Synthetic demo data coverage is incomplete beyond the hardware-accepted HOME, MOTOR, and TANKS pages. | Hardware review confirmed visible deterministic orange TESTDATEN on HOME/MOTOR/TANKS; other intended-page coverage was not accepted or verified. | Open; do not infer broader synthetic coverage. |
| KB-004 | After upload/reset HOME is selected but its coordinates are initially not visible; pressing the Burger-Symbol makes them appear. | User hardware review, 2026-10-04. Cause not established in the restored source state. | Open; prove the startup/layout cause before changing HOME construction order. |
| KB-005 | HOME coordinate font has not been successfully enlarged. | User hardware review, 2026-10-04; Montserrat 64 was unavailable and the transform attempt was rejected. | Open; handle separately from startup repair and inactivity work. |
| KB-006 | Five-minute inactivity return to HOME is not confirmed as implemented. | User hardware review, 2026-10-04. | Open; do not claim implemented until verified. |
| KB-007 | A combined HOME startup/order/font-transform attempt caused a white screen and was undone. | User hardware review, 2026-10-04. | Rejected; do not repeat transform scaling or combine HOME fixes. |

No additional confirmed runtime bugs are recorded in the migrated working-state information. Add entries only with reproducible evidence or preserved rejection diagnostics.
