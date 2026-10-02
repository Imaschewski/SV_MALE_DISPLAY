# Known Bugs and Limitations

Record reproducible issues and preserve diagnostics. Do not turn unverified requirements into bug claims.

| ID | Issue / limitation | Evidence | Status |
| --- | --- | --- | --- |
| KB-001 | The local native test run is blocked when `gcc` or `g++` is unavailable. `project-check` reports `SKIPPED_NATIVE_TESTS`; all other local checks still run. The checkpoint script pushes a provisional feature-branch commit and waits for the exact-SHA native CI result. | `pio test -e native` requires a host compiler; `CHECKPOINTED` is recorded only after exact-commit CI success. | Open validation constraint. |
| KB-002 | The legacy requirements snapshot includes behaviors not established as implemented or accepted by the current working-state record. | `docs/REQUIREMENTS_SNAPSHOT.md` compared with migrated acceptance records. | Documentation scope warning; do not infer implementation. |
| KB-003 | Synthetic demo data coverage is incomplete beyond the hardware-accepted HOME, MOTOR, and TANKS pages. | Hardware review confirmed visible deterministic orange TESTDATEN on HOME/MOTOR/TANKS; other intended-page coverage was not accepted or verified. | Open; do not infer broader synthetic coverage. |

No additional confirmed runtime bugs are recorded in the migrated working-state information. Add entries only with reproducible evidence or preserved rejection diagnostics.
