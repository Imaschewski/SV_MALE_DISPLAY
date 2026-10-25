# Accepted System Architecture

Decision: D-011, accepted 2026-10-01. HALMET and Display are separate firmware projects.

## Confirmed Sister Project and Boundary (2026-10-18)

- HALMET repository: `C:\Projekte\SV_MALE\HALMET\SV_MALE_HALMET`; Display: `C:\Projekte\SV_MALE\DISPLAY`. Separate source trees and Git histories.
- HALMET is based directly on official Hat Labs upstream `hatlabs/HALMET-example-firmware`, branch `main`, base commit `20d2a944cf4df9d7ca3ad97036b644037d31db67`.
- HALMET maintains its own `AI_WORKING_STATE.md` and `docs/project/ARCHITECTURE.md`, `CURRENT_STATE.md`, `DECISIONS.md`, and `DISPLAY_INTERFACE.md`.
- HALMET is the single source of truth for acquisition, NMEA 2000 reception, raw values, calibration, linearization, sensor filtering, plausibility checks, unit conversion, validity, age/timestamps, persistent calibration data, and normalized values.
- Display owns HMI, interaction, graphs, the 36-hour history, trends, weather interpretation/hints, solar calculation, moon phase, calibration-assistant operation, visual animation, and display-only damping. It must not repair sensor quality by filtering measurements.
- Sources share one downstream path: `SIMULATION: SyntheticDataProvider -> AppModel`; `REALDATA: HALMET -> AppModel`; then `AppModel -> Model -> UI / history / calculations`. Connecting HALMET must not require reimplementing Display domain logic.
- Commands flow back from Display to HALMET for alarm acknowledgement, calibration actions and calibration values. Other control commands require explicit agreement.
- Calibration flow: Display requests an action; HALMET acquires the real raw value, computes/checks, persists, and confirms; Display updates presentation/status. Existing local calibration remains untouched as a transitional implementation, not a competing permanent authority.
- HALMET supplies normalized `significant_wave_height_m`, `wave_period_s`, and `roll_degrees`, with validity and age. Significant wave height is computed on HALMET, never reconstructed from heave on Display. Display needs no PGN or physical-sensor knowledge.
- Transport is now Modbus RTU over RS-485. The sole leading [shared interface contract](../../../HALMET/SV_MALE_HALMET/docs/project/DISPLAY_INTERFACE.md) owns wire definitions; its register map remains DRAFT, not implementation-binding. Do not invent frames or approve unverified pins.
- Share decisions about ownership, required data, direction, validity/status, calibration workflows, and the future agreed protocol only. No automatic synchronization or copying of project-specific implementation details.

This confirmed boundary expands older "HMI-only" wording below to explicitly include Display interpretation and calculations. It does not implement transport or certify hardware behavior.

## Hardware and Data Flow

- System controller: Hat Labs HALMET.
- HMI: Waveshare ESP32-S3-Touch-LCD-7B, 1024 x 600.

```text
Local sensors ----+
                  +--> HALMET <-- Modbus RTU / RS-485 --> Display
NMEA 2000 --------+
```

The Display consumes application-level data only. It does not connect directly to the NMEA 2000 network.

## Shared Provider Model (D-012)

`SyntheticDataProvider` and the future `UARTDataProvider` populate the same `AppModel`. Provider selection belongs in the application layer, outside the UI. Synthetic data is temporary development data. Switching to real UART data must not require page redesign. Stage A defines `AppModel`; it does not add either provider or change the existing UI/model API.

## Application Value Metadata (D-013)

Every displayed application value carries its value, unit, validity, application-level source, and timestamp/age. `ValueSource::Synthetic` and `ValueSource::UartApplication` explicitly distinguish synthetic from real data, so no separate origin flag is needed. Invalid, stale, unavailable, or metadata-incomplete values cannot be read through the `AppValue` accessor as measurements. Exact stale timeout limits remain open.

## Catalogue, Units, History, and Alarms (D-014-D-018)

- D-014: model transport (`Unknown`, `Local`, `UART`) independently from origin (`Unknown`, `Real`, `Synthetic`, `Replay`).
- D-015: store canonical internal units and convert/format centrally once for presentation. Pages do not perform independent unit conversions.
- D-016: `DATA_CATALOGUE.md` is the authoritative field/ownership contract. Unsupported mappings, limits, rates, capacities, freshness timeouts, and display formats are explicitly OPEN.
- D-017: all time-series values live in a centralized, bounded `HistoryStore` with fixed-capacity storage; do not allocate/deallocate history on a cyclic heap path. Capacity, sampling, and retention values remain OPEN.
- D-018: alarm state is exposed through a separate read-only `AlarmViewModel`. HALMET alone owns alarm state/history and horn control. A Display acknowledgement is a command request to HALMET, never a local state transition.

The source and local-receive timestamps are distinct fields. Source time is UTC Unix milliseconds; the local receive clock basis remains OPEN. On UART loss, UART-derived values follow the catalogue freshness policy and existing alarm views are retained rather than cleared.

## Ownership

HALMET owns sensor acquisition, NMEA 2000 communication, sensor conversion and calibration, alarm authority/state/history, horn control, and application-data generation. HALMET remains operational if the Display or UART fails.

Display owns UI rendering, touch interaction, non-safety-critical HMI preferences, and sending user commands to HALMET. Display must not implement NMEA 2000/CAN or PGN handling, HALMET internals, sensor acquisition/conversion/calibration, alarm authority/state ownership, horn control, or safety-critical persistence.

## Display Code Boundary

These Display files must follow the application-level UART boundary:

- `include/protocol.h` and `src/protocol.cpp`: UART application messages and protocol utilities only; no NMEA 2000, CAN, PGNs, or HALMET internals.
- `include/app_types.h`: application-level values and metadata, independent of sensor-bus types.
- `src/main.cpp`: route received application messages into the Display model and send user commands upstream; no acquisition logic.
- `include/ui.h` and `src/ui.cpp`: render the model and collect HMI interaction; do not own alarm authority or sensor logic.

Display-local RGB, touch, LVGL, and backlight drivers remain responsible only for HMI hardware. They are not sensor/acquisition interfaces.

## Stage A Implementation Gaps

These are documentation findings for a later isolated implementation; this architecture task does not modify them. The current `AppModel` source enum conflates source with transport/origin, its validity enum differs from D-016 freshness states, its units are partly presentation units, its metadata lacks separate source/receive timestamps and quality/error code, and the current model lacks catalogue fields, `HistoryStore`, and `AlarmViewModel`. Preserve the legacy `Model` and existing UI until a separately approved migration.

## Development Order (transport decision updated 2026-10-25)

- Phase A: UI development, synthetic data, page design, settings dialogs, and user interaction.
- Phase B: define the required application-level data fields.
- Phase C: agree register semantics and mapping in the sole shared Modbus contract after the application data catalogue is stable.
- Phase D: integrate HALMET and Display.

Transport and confirmed Display hardware are defined below. Measurement mapping, freshness and command lifecycle remain open in the shared contract. Older references to a future UART provider or UART messages do not authorize a custom wire protocol.

## Shared Modbus Interface: HALMET <-> DISPLAY (2026-10-25)

The sole leading contract is
[HALMET DISPLAY_INTERFACE.md](../../../HALMET/SV_MALE_HALMET/docs/project/DISPLAY_INTERFACE.md).
This document references it; no parallel register table is maintained here.

- Modbus RTU over 2-wire RS-485: Display master/client, HALMET slave/server at
  address 1, 19200 baud, 8 data bits, even parity, 1 stop bit (8E1).
- No broadcast commands and no custom frame, CRC or ACK structure. Use standard
  Modbus functions and a maintained Modbus library.
- Confirmed Display hardware: integrated Waveshare ESP32-S3-Touch-LCD-7B RS-485
  port, GPIO16 TX, GPIO15 RX, automatic hardware direction switching and
  switchable 120-ohm termination.
- HALMET requires an external 3.3 V RS-485 transceiver. GPIO17 TX, GPIO16 RX and
  GPIO32 DE/RE are implementation proposals only, not approved against the full
  board pinout or on hardware.
- The former direct TTL connection, Display GPIO43/GPIO44, 115200/8N1 and
  RS-485-as-fallback decision are explicitly superseded.
- Supplies remain separate; HALMET does not power Display. No 3.3 V or 5 V
  supply connection between boards.
- NMEA 2000 stays on HALMET. Only normalized data needed for display, storage or
  calculations crosses this interface, never raw N2K telegrams.
- HALMET owns command processing and alarm state. Without a real HALMET alarm
  backend, ALARM_ACK must return REJECTED, never simulated success.

The register map is **STATUS: DRAFT – NICHT IMPLEMENTIERUNGSVERBINDLICH** in the
leading contract. This documentation does not implement transport, approve
HALMET pins or change accepted Display behavior. Alarm presentation on
communication loss remains explicitly open; no existing behavior is changed.