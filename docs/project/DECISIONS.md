# Decisions

Use stable IDs. New decisions supersede earlier ones explicitly; do not erase the decision history.

| ID | Date | Decision | Status / supersedes |
| --- | --- | --- | --- |
| D-001 | 2026-10-01 | Commit `7d1702e` is the authoritative hardware-accepted project baseline. | Current; supersedes the `3f22ebc` baseline designation only. |
| D-002 | 2026-10-01 | Preserve the MOTOR display behavior present in `7d1702e`; treat it as accepted functionality requiring regression protection. | Current. |
| D-003 | 2026-10-01 | Protected stashes are unfinished WIP; do not apply, inspect, modify, or delete them. | Current. |
| D-004 | 2026-10-01 | Perform work only on a feature branch, never directly on `master`; never automatically merge to `master`. | Current. |
| D-005 | 2026-10-01 | Execute one migration phase at a time. After each phase, show the exact diff, run validation, and wait for user approval before continuing. | Current. |
| D-006 | 2026-10-01 | Do not retire `AI_WORKING_STATE.md` until all information has been migrated, reviewed, and approved. | Current. |
| D-007 | 2026-10-01 | Do not change visual UI behavior during the project-memory migration. | Current. |
| D-008 | 2026-10-01 | The exact phrase `ACCEPTED ON HARDWARE` is the proposed acceptance trigger for memory maintenance and checkpoint workflow, subject to the approved automation and explicit safety gates. | Current workflow requirement; physical acceptance remains human-only. |
| D-009 | 2026-10-01 | When local native tests are skipped for missing `gcc`/`g++`, pass all available local checks, create and push a descriptive `PROVISIONAL:` commit on the current feature branch, and wait for GitHub Actions on that exact SHA. After the named native-test job succeeds, record `CHECKPOINTED` in a separate memory-only commit. | Current; pending CI stays provisional; failed CI requires correction or a new revert commit. Never force-push or merge automatically. |
