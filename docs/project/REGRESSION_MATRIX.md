# Regression Matrix

Entries are planned until implemented and run. A planned check is not a passing check. Every accepted feature must map to a deterministic check where technically possible; hardware-only evidence remains separately identified.

| Feature / behavior | Deterministic regression | Hardware check | Status |
| --- | --- | --- | --- |
| Waveshare 7B firmware compatibility | `pio run -e waveshare_7b` | Boot/display smoke check | Existing build command; repeat per phase as required. |
| Navigation and all pages | Page-state and rectangle geometry for every page with navigation visible and hidden | Verify screen appearance | Planned. |
| Burger menu (D-019) | Assert the seven mandatory entries in exact order, flat hierarchy, simultaneous visibility when shown, HOME selected after startup, and page selection does not hide the menu | Verify top-left toggle, existing hide/show behavior, and content-area resizing remain unchanged | Planned; requirement in `BURGER_MENU_SPEC.md`. |
| HOME drawer and navigation | HOME geometry for drawer visible/hidden crossed with navigation visible/hidden (all four combinations) | Verify drawer movement/appearance | Planned. |
| MOTOR page (AF-007) | Assert page title, three panel labels, exact placeholder strings, and accepted panel rectangles | Compare with accepted `7d1702e` behavior | Planned; preserve placeholders and layout. |
| HOME coordinates (AF-008) | With N2K true, verify latitude then longitude; with N2K false, verify both placeholder strings | Verify coordinate legibility | Planned. |
| Status indicators (AF-005) | Deterministic GPS/N2K/HALMET online/offline state mapping | Verify offline gray appearance | Planned. |
| Weather hints | PlatformIO Unity cases for every `weather_hint` outcome and gale thresholds | Not required for pure logic | Suite configured; local run blocked by unavailable `gcc`/`g++`; run in GitHub Actions. |
| AppModel value metadata (D-012/D-013) | Verify validity-gated access, unit/source metadata, synthetic versus UART source, timestamps/age, and invalid zero rejection | Not required for pure logic | Stage A suite added; local execution depends on native host compiler. |
| Application catalogue (D-014-D-018) | Verify each catalogue ID, ownership, transport/origin separation, canonical unit, invalid/stale presentation, and OPEN constraints are documented | Not required for pure logic | Documentation contract; tests follow when implementation is separately approved. |
| Central unit conversion (D-015) | Conversion tests for every approved canonical-to-display unit mapping | Visual formatting review | Planned; do not duplicate conversion in page code. |
| HistoryStore bounds (D-017) | Empty/full/overflow and fixed-capacity retention tests | Verify plotted history | Planned; capacities/rates remain OPEN. |
| AlarmViewModel (D-018) | Read-only mirror, HALMET sequence/revision, acknowledgement request does not mutate local state, UART loss does not clear view | Alarm display review without horn actuation | Planned; alarm protocol details remain OPEN. |
| Synthetic datasets | Deterministic expected samples and bounds | Not required for pure logic | Planned. |
| History bounds | Empty, minimum, maximum, and overflow/retention cases | Not required for pure logic | Planned. |
| Persistent settings validation | Valid, invalid, missing, and boundary values | Verify persistence on target if storage is added | Planned. |
| Latin glyphs (AF-006) | Check required glyph/font coverage where feasible | Render `é`, `ä`, and `ü` on target | Planned. |
| Display/touch hardware operation (AF-001) | Firmware build only; hardware behavior is not fully unit-testable | Display and touch smoke check | Hardware verification required. |
| Backlight behavior | Deterministic active-low PWM mapping if exposed as pure logic | Verify wake/brightness behavior | Planned; existing hardware fact is PWM 0 = maximum. |

Calibration mathematics is excluded until a formal specification is accepted. Add a regression entry only after that acceptance.
