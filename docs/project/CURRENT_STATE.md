# Current State

## Authority

- Authoritative hardware-accepted baseline: commit `7d1702e` (`Update HOME layout and N2K coordinate display`).
- The current MOTOR display at that commit is accepted and must remain unchanged during migration.
- Commit `3f22ebc` is superseded as the project baseline and remains in Git history.
- Target: Waveshare ESP32-S3-Touch-LCD-7B, 1024 x 600, LVGL 9.2.2; PlatformIO environment: `waveshare_7b`.
- The requirements snapshot is historical input, not proof that every listed behavior is implemented or accepted.

## Accepted System Architecture (D-011)

Hat Labs HALMET is the system controller and runs a separate firmware project from the Waveshare ESP32-S3-Touch-LCD-7B HMI (1024 x 600). Local sensors and NMEA 2000 feed HALMET; Display receives normalized data over Modbus RTU / RS-485 and sends command requests to HALMET. Display owns no acquisition, CAN/NMEA 2000, sensor conversion/calibration, alarm authority/state/history, horn control, or safety-critical persistence. HALMET remains operational if the link or Display fails. Display interpretation and history ownership follow the newer architecture clarification.

See [ARCHITECTURE.md](ARCHITECTURE.md) for ownership and development order, and [DATA_SOURCES.md](DATA_SOURCES.md) for the application-value contract.

## Shared Interface Update (2026-10-25, documentation only)

- Sole leading contract: [HALMET DISPLAY_INTERFACE.md](../../../HALMET/SV_MALE_HALMET/docs/project/DISPLAY_INTERFACE.md); no Display-side register table.
- Modbus RTU over 2-wire RS-485; Display master/client, HALMET slave/server 1,
  19200 baud / 8E1. No broadcast commands or custom frame/CRC/ACK structure.
- Confirmed: integrated Waveshare 7B RS-485 port, GPIO16 TX / GPIO15 RX,
  automatic hardware direction switching, switchable 120-ohm termination.
- Direct TTL, Display GPIO43/GPIO44 and 115200/8N1 are superseded.
- HALMET external 3.3 V transceiver required; TX17/RX16/DE-RE32 are unapproved
  implementation proposals pending full board-pin and hardware checks.
- N2K stays on HALMET; only normalized data needed for display, storage or
  calculations is transferred, never raw N2K telegrams.
- Register map: **STATUS: DRAFT – NICHT IMPLEMENTIERUNGSVERBINDLICH**.
  Lifecycle, restart, quality/age, polling/timeouts, measurement registers and
  Display alarm behavior on link loss remain open in the leading contract.
- Display still has no Modbus client. Alarm acknowledgement currently reports
  TransportUnavailable; HALMET without a real alarm backend must return REJECTED.
- No firmware, build, test or hardware acceptance is implied by this update.
  Older implementation-status entries below are historical, not a new interface
  specification.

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

## Accepted UI Terminology

Use these terms consistently in future feature work, implementation plans, reviews, bug reports, and documentation:

| Term | Definition |
| --- | --- |
| Statusleiste | Top status bar across the full display width. |
| Burger-Menü | Left navigation menu, including collapsed and expanded states. |
| Schubladen-Menü | Right-side area with the four information tiles on HOME. |
| Hauptbildschirm | Central content area used by the currently active screen. |

Screen names: HOME-Screen, MOTOR-Screen, TANKS-Screen, WETTER-Screen, GRAPHEN-Screen, ALARME-Screen, and SETUP-Screen.

## Current Restored Hardware State: `HARDWARE_ACCEPTED`

User hardware review: `ACCEPTED ON HARDWARE`, 2026-10-04. This describes the restored working state; no checkpoint commit is implied.

### Working and Accepted

- Display starts normally without a white screen; orange synthetic test data and the `TESTDATEN` indication are visible.
- The Burger-Menü responds, can be shown/hidden, and the Hauptbildschirm resizes with it.
- The Schubladen-Menü works and collapses completely; only the Schubladen-Griff remains visible when collapsed.
- All menu screens open without a crash.
- Statusleiste shows `N2K` instead of the network icon and `Local Time` before the local-time value.
- Latitude has no trailing comma.
- Depth warning, TWS Beaufort line, and TWD compass text work as currently implemented.
- HALMET, UART, and NMEA 2000 integration have not started; accepted architecture is unchanged.

### Unresolved

- After upload/reset, HOME is selected but coordinate content is initially not visible; coordinates appear after pressing the Burger-Symbol.
- Coordinate font enlargement was not successfully completed.
- Five-minute inactivity return to HOME is not confirmed as implemented.
- Synthetic test-data coverage remains incomplete on some intended screens (KB-003).

### Rejected Attempt and Next Sequence

- The combined HOME startup/order/font-transform attempt caused a white screen and was undone. Do not repeat object-transform scaling, combine these fixes, or change HOME construction order without first proving the cause.
- Address remaining HOME issues separately: (1) show existing coordinates immediately after reset, (2) safely enlarge the coordinate font, (3) implement and verify inactivity return.
- For each visual UI iteration use: code change → build → upload → hardware test → stop.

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
