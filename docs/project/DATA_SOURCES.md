# Application Data Sources

This contract is part of accepted architecture decisions D-011 through D-018. The authoritative field definitions are in `DATA_CATALOGUE.md`; this document describes the shared source/metadata and freshness contract, not UART wire encoding.

## Source Path

Local sensor readings and data received from NMEA 2000 are acquired and interpreted by HALMET. HALMET generates application-level values and sends them over UART. Display consumes those messages only. NMEA 2000/CAN, PGNs, sensor buses, and HALMET internals are not Display data sources.

## UTC and Position-Based Local Time

UTC is expected as the HALMET-owned `system.utc_time` application value (UTC Unix milliseconds); the Display does not read NMEA 2000 directly. The current firmware has no active UTC-time input path, so the status bar keeps UTC date/time as placeholders until that application value is supplied. Position-based local time additionally requires a coordinate-to-IANA-time-zone resolver with geographic boundary data and time-zone rules including daylight-saving transitions. No such resolver or data set is currently included; local time remains a placeholder until this component is selected and integrated.

## Required Value Metadata (D-013, D-014, D-016)

Every displayed application value in `AppModel` carries the catalogue semantic field ID, value, canonical unit, validity (`Unavailable`, `Valid`, `Stale`, `Error`), transport (`Unknown`, `Local`, `UART`), origin (`Unknown`, `Real`, `Synthetic`, `Replay`), source timestamp, local receive timestamp, and optional quality/error code.

Transport and origin are independent: e.g. a synthetic provider is Local + Synthetic, HALMET data is UART + Real, and replay may be Local + Replay. No source field is used to infer the other dimension.

Source time is UTC Unix milliseconds. Local receive time is recorded separately; its clock basis is OPEN. Age is a derived duration in milliseconds. A missing source timestamp is not silently replaced with receive time. Range, rate, freshness timeout, protocol encoding, and field-level mapping details are OPEN unless `DATA_CATALOGUE.md` cites an accepted definition.

## Freshness and Failure Behavior

- Valid: show the value normally; Synthetic origin also uses orange and the global `TESTDATEN` indicator.
- Stale: retain the last value with an explicit stale indication and age.
- Unavailable: show dashes or `NICHT VERFÜGBAR`.
- Error: show an explicit error indication and quality/error code when present.
- Missing data is never substituted by a valid-looking zero. Exact timeout values are configurable and OPEN.
- On UART loss, mark UART-derived measurements unavailable per the configured policy, show communication loss, and retain displayed alarm state.

## Synthetic and Invalid Data

The accepted design uses a central `SyntheticDataProvider` with the same catalogue fields and `AppModel` as the future `UARTDataProvider`. The deterministic scenario catalogue is in `DATA_CATALOGUE.md`. No provider is implemented by this documentation update. Synthetic data is temporary development data, visibly marked `TESTDATEN`, and shown in orange; uncontrolled randomness is prohibited.

## Alarm and History Sources

HALMET is the sole source/owner of alarm authority and alarm history. Display receives a read-only `AlarmViewModel`; acknowledgement is only a request to HALMET. Time series are centralized in a bounded `HistoryStore` as specified by D-017. The alarm and history structures and their open limits are documented in `DATA_CATALOGUE.md`.