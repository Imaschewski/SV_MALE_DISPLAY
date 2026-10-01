# Accepted System Architecture

Decision: D-011, accepted 2026-10-01. HALMET and Display are separate firmware projects.

## Hardware and Data Flow

- System controller: Hat Labs HALMET.
- HMI: Waveshare ESP32-S3-Touch-LCD-7B, 1024 x 600.

```text
Local sensors ----+
                  +--> HALMET --> UART application protocol --> Display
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

## Development Order

- Phase A: UI development, synthetic data, page design, settings dialogs, and user interaction.
- Phase B: define the required application-level data fields.
- Phase C: define the UART protocol after the application data catalogue is stable.
- Phase D: integrate HALMET and Display.

UART pins, electrical levels, baud rate, framing, schema, checksum, update rates, acknowledgements, and protocol version remain OPEN. No values are implied by this architecture decision.