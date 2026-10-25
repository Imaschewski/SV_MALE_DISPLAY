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
| D-010 | 2026-10-01 | HALMET is the system controller. The display is an HMI that consumes application-level UART data only and is not responsible for acquisition, alarm authority/state ownership, calibration, or sensor conversion. | Superseded by D-011; retained as the earlier partial boundary decision. |
| D-011 | 2026-10-01 | Accept the separate HALMET and Display firmware architecture: local sensors and NMEA 2000 feed HALMET; HALMET owns acquisition, conversion/calibration, alarm authority/history/horn, and application-data generation; Display is an HMI-only UART application-data consumer that sends user commands upstream. | Accepted; supersedes D-010's partial boundary and any older direct-NMEA-to-Display direction. Full ownership, data contract, development order, and open parameters are in `ARCHITECTURE.md` and `DATA_SOURCES.md`. |
| D-012 | 2026-10-01 | `SyntheticDataProvider` and future `UARTDataProvider` populate the same `AppModel`; provider selection is outside the UI. Synthetic data is temporary development data, and replacing it with real UART data requires no page redesign. | Accepted; provider implementations are staged separately. |
| D-013 | 2026-10-01 | Every displayed application value carries value, unit, validity, source, and timestamp/age. `ValueSource::Synthetic` and `ValueSource::UartApplication` explicitly distinguish synthetic from real data without redundant origin metadata. Invalid or stale values are not readable as valid zeroes. | Accepted; exact stale timeout limits remain open. |
| D-014 | 2026-10-01 | Data transport (`Unknown`, `Local`, `UART`) and data origin (`Unknown`, `Real`, `Synthetic`, `Replay`) are independent metadata dimensions. | Accepted; never infer synthetic/real/replay origin from transport. |
| D-015 | 2026-10-01 | Application values use the canonical internal units in `DATA_CATALOGUE.md`; all conversion and formatting for display occur in one centralized layer, not independently in UI pages. | Accepted; unspecified formats and limits remain OPEN. |
| D-016 | 2026-10-01 | `DATA_CATALOGUE.md` is the authoritative application-field contract, including ownership, source, units, validity presentation, editability, history, and synthetic coverage. | Accepted; unsupported ranges, rates, mappings, capacities, formats, and timeouts remain OPEN. |
| D-017 | 2026-10-01 | Time-series data is held in a centralized bounded `HistoryStore` with fixed-capacity storage and no cyclic heap allocation. | Accepted; capacities, sampling rates, and retention remain OPEN. |
| D-018 | 2026-10-01 | Alarm display data uses a separate read-only `AlarmViewModel`; HALMET remains the sole alarm authority. Display acknowledgement is only a command request and cannot change or terminate alarm state locally. | Accepted; alarm enums, sequencing, and command result details remain OPEN. |
| D-019 | 2026-10-02 | Accept a flat burger menu with mandatory entries in this order: HOME, MOTOR, TANKS, WETTER, GRAPHEN, ALARME, SETUP. All entries are visible together when the menu is shown; HOME is selected after startup; selecting a page does not hide the menu. Preserve the top-left burger button, existing hide/show behavior, and content-area resizing. No per-entry icons are required. | Current accepted product requirement; specification in `BURGER_MENU_SPEC.md`. Firmware implementation and hardware acceptance are not implied. |
| D-020 | 2026-10-25 | Use Modbus RTU over 2-wire RS-485: Display master/client, HALMET slave/server 1, 19200 baud / 8E1. No broadcast commands or custom frame/CRC/ACK structure; use standard Modbus functions and a maintained library. The sole leading wire contract is [HALMET DISPLAY_INTERFACE.md](../../../HALMET/SV_MALE_HALMET/docs/project/DISPLAY_INTERFACE.md); no duplicate register table here. Only required normalized data crosses the link, never raw N2K telegrams. | Current; explicitly supersedes direct TTL, Display GPIO43/GPIO44, 115200/8N1 and RS-485-as-fallback. Ownership remains unchanged. Register map is DRAFT, not implementation-binding; HALMET pins remain unapproved. No firmware or hardware acceptance implied. |

## Supersession Record

No earlier direct-NMEA-to-Display architecture decision was found in the current project-memory records. Any such direction encountered in older material is superseded by D-011; references to N2K status or coordinates describe application values shown by the HMI and do not authorize a direct NMEA 2000 connection.

D-020 fixes the transport while leaving the existing logical field catalogue
and accepted UI/domain behavior intact. Confirmed Display hardware is the
integrated Waveshare 7B RS-485 port (TX GPIO16, RX GPIO15, automatic hardware
direction switching, switchable 120-ohm termination). HALMET needs an external
3.3 V transceiver; TX GPIO17, RX GPIO16 and DE/RE GPIO32 remain proposals pending
full board-pin and hardware checks. Register semantics, command lifecycle and
open decisions are maintained only in the leading contract. Without a real
HALMET alarm backend, ALARM_ACK must return REJECTED, never simulated success.
