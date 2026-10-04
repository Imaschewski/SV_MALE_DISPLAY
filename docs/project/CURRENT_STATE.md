# Current State

## Authority

- Authoritative hardware-accepted baseline: commit `7d1702e` (`Update HOME layout and N2K coordinate display`).
- The current MOTOR display at that commit is accepted and must remain unchanged during migration.
- Commit `3f22ebc` is superseded as the project baseline and remains in Git history.
- Target: Waveshare ESP32-S3-Touch-LCD-7B, 1024 x 600, LVGL 9.2.2; PlatformIO environment: `waveshare_7b`.
- The requirements snapshot is historical input, not proof that every listed behavior is implemented or accepted.

## Accepted System Architecture (D-011)

Hat Labs HALMET is the system controller and runs a separate firmware project from the Waveshare ESP32-S3-Touch-LCD-7B HMI (1024 x 600). Accepted flow: local sensors and NMEA 2000 feed HALMET; HALMET sends application-level UART data to Display. Display is HMI-only and sends user commands to HALMET. It owns no acquisition, CAN/NMEA 2000, sensor conversion/calibration, alarm authority/state/history, horn control, or safety-critical persistence. HALMET remains operational if UART or Display fails.

See `ARCHITECTURE.md` for ownership and development order, and `DATA_SOURCES.md` for the application-value contract. UART hardware/protocol parameters remain open until the application data catalogue is stable; do not invent values.

## Active Work

- Phase 1: create and review project-memory documents on a feature branch.
- Scope: documentation only. Do not change firmware behavior or protected hardware files.
- Do not apply, inspect, modify, or delete either protected stash.
- Do not work directly on `master`; do not merge automatically into `master`.
- Complete one migration phase at a time. After each phase, show the exact diff, run validation, and wait for user approval.
- Do not retire `AI_WORKING_STATE.md` until its information has been migrated, reviewed, and approved.

## Working States

`CLEAN_BASELINE`, `PLANNING`, `PROVISIONAL_CHANGE`, `BUILD_PASSED`, `HARDWARE_TEST_PENDING`, `HARDWARE_REJECTED`, `HARDWARE_ACCEPTED`, `CHECKPOINTED`.

The accepted hardware baseline does not imply acceptance of later provisional firmware changes. Do not call a firmware iteration complete before `HARDWARE_ACCEPTED`.

## Native-Test Checkpoint Protocol

- If local `gcc` or `g++` is unavailable, `project-check` reports `SKIPPED_NATIVE_TESTS` while still running the firmware build and project-memory checks.
- After all available local checks pass and hardware acceptance is recorded, the checkpoint script creates a descriptive `PROVISIONAL:` commit on the current feature branch and pushes that branch to start GitHub Actions.
- The provisional commit remains provisional while CI is pending or failed. A failed native job requires correction or a new revert commit; history is not rewritten.
- Only a successful `Native unit tests` job for the exact full provisional commit SHA permits a later memory-only commit to record that SHA as `CHECKPOINTED` with its CI run ID.
- If local native tests are available, they must pass locally; no provisional bypass is allowed for a failed local test.
- Never create provisional commits on `master`, force-push, or merge automatically.

## CI-Verified Checkpoint Ledger

The checkpoint script appends an entry here only after the exact provisional SHA has a successful GitHub Actions native-test job.

## Confirmed Platform and UI Facts

- Display, touch, USB-UART upload, and LVGL operation are recorded as working on hardware in the legacy working state.
- Backlight PWM is active-low: PWM 0 is maximum brightness.
- Main navigation/submenu framework, sharp-cornered tiles/windows, hideable left menu with content reflow, and the right HOME instrument drawer are recorded as hardware-tested; the drawer is recorded as accepted.
- GPS, N2K, and HALMET status indicators show gray when offline.
- Latin characters including `é`, `ä`, and `ü` are recorded as working on hardware; extra characters are supplied by `src/sv_latin_fonts.c`.
- The legacy working state records the next HOME iteration as title/call sign, latitude before longitude, maximum fitting coordinate size, and N2K-gated coordinates. The `7d1702e` baseline supersedes the old commit anchor; confirm this iteration's final visible details against the accepted implementation when regression cases are formalized.

## Current iteration: `HARDWARE_ACCEPTED`

Acceptance phrase: `ACCEPTED ON HARDWARE` (2026-10-02).

- The deterministic SyntheticDataProvider visibly supplies TESTDATEN on HOME, MOTOR, and TANKS; synthetic values are orange.
- The display starts, HOME works, and page/menu switching remains stable while synthetic updates continue.
- Remaining limitation: synthetic demo data does not yet cover every intended page. See `KNOWN_BUGS.md` (KB-003).
- HALMET, UART, and NMEA 2000 integrations remain unstarted. Accepted architecture is unchanged.

## Status Bar Hardware Acceptance (2026-10-04)

Acceptance phrase: `ACCEPTED ON HARDWARE`.

- The former N2K network icon is replaced by the text `N2K`; its existing status-bool and color behavior is unchanged.
- `Local Time` appears immediately before the existing local-time value.
- GPS/HALMET status behavior, date/UTC/local time data handling, pages, and navigation remain unchanged.
- User confirmed the status bar update passed hardware review.

## Accepted Burger Menu Requirement (D-019)

- The mandatory flat menu order is HOME, MOTOR, TANKS, WETTER, GRAPHEN, ALARME, SETUP.
- All seven entries are visible together whenever the menu is shown; there are no submenus, conditional entries, or per-entry icons.
- HOME is selected after startup. Selecting a page does not automatically hide the menu.
- Preserve the top-left burger button, existing hide/show behavior, and content-area resizing.
- This is an accepted product requirement, not confirmation that the firmware implements all entries or that the requirement has been accepted on hardware. See `BURGER_MENU_SPEC.md`.
