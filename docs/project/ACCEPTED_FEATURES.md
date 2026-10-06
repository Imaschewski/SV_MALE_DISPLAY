# Accepted Features

Acceptance here means hardware acceptance recorded by the user or in the migrated working state. Preserve accepted behavior unless the user explicitly approves a separate feature change.

| ID | Accepted behavior | Evidence / baseline | Regression protection |
| --- | --- | --- | --- |
| AF-001 | Display, touch, USB-UART upload, and LVGL operation on the Waveshare 7B target. | Hardware-tested record; baseline `7d1702e`. | Firmware build plus documented hardware smoke check. |
| AF-002 | Main navigation and submenu framework; sharp-cornered tiles and windows. | Hardware-tested record; baseline `7d1702e`. | Page-state and geometry tests; hardware appearance check. |
| AF-003 | Hideable left navigation with content using the freed space. | Hardware-tested record; baseline `7d1702e`. | Navigation-visible/hidden geometry cases for each page. |
| AF-004 | HOME right-side instrument drawer. | Explicitly hardware-tested and accepted in legacy working state; baseline `7d1702e`. | HOME geometry for drawer visible/hidden and navigation combinations. |
| AF-005 | GPS, N2K, and HALMET status indicators; offline states are gray. | Hardware-tested record; baseline `7d1702e`. | Deterministic status-state checks plus hardware appearance check. |
| AF-006 | Latin special characters including `é`, `ä`, and `ü`; extra glyphs use `src/sv_latin_fonts.c`. | Hardware-tested record; baseline `7d1702e`. | Font/glyph availability check where feasible plus hardware rendering check. |
| AF-007 | Current MOTOR page and its displayed behavior, unchanged. | User-confirmed hardware acceptance of `7d1702e`. | Characterize exact page title, panel labels/placeholders, and geometry. |
| AF-008 | Current HOME title/call sign and N2K-gated coordinate display at the accepted baseline. | User-confirmed hardware acceptance of `7d1702e`; source implementation in that baseline. | Deterministic model-to-label checks for N2K true/false and HOME geometry. |

## Hardware-Verified Synthetic Data Milestone

On 2026-10-02, the user confirmed `ACCEPTED ON HARDWARE`: the deterministic SyntheticDataProvider displays orange `TESTDATEN` values on HOME, MOTOR, and TANKS; startup and menu page switching are stable while updates continue. This is a hardware-verified milestone for those pages only. Broader synthetic coverage remains incomplete (KB-003). No HALMET, UART, or NMEA 2000 integration is included.

## Hardware-Verified Status Bar Update

On 2026-10-04, the user confirmed `ACCEPTED ON HARDWARE`: the N2K network icon is shown as `N2K` text, `Local Time` precedes the existing local-time value, and existing status functionality is unchanged. This acceptance covers the status-bar presentation only.

## Restored Integrated Hardware State

On 2026-10-04, the user confirmed `ACCEPTED ON HARDWARE` for the restored state: normal startup without a white screen, visible orange synthetic data and `TESTDATEN`, stable Burger-Menü behavior and Hauptbildschirm resizing, stable access to all menu screens, and a Schubladen-Menü that fully collapses with only its Schubladen-Griff visible. The accepted Statusleiste labels, comma-free latitude, depth warning, TWS Beaufort line, and TWD compass text also remain working. HOME startup coordinate visibility, coordinate font enlargement, inactivity return, and broader synthetic coverage remain unresolved; see `KNOWN_BUGS.md`.

## MOTOR Characterization

At `7d1702e`, the MOTOR page is titled `MOTOR` and displays three panels:

- `DREHZAHL / MASCHINENSTUNDEN`: `---- rpm` and `---.- h`.
- `DIESELTANK`: `-- %` and `-- l`.
- `WEITERE MOTORDATEN`: `NICHT VERFÜGBAR`.

These visible placeholders and panel arrangement are accepted behavior. Do not infer that RPM, hours, or diesel values are dynamically rendered on this page. Any change requires separate approval.
