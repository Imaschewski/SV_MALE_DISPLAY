# Application Data Sources

This contract is part of accepted architecture decisions D-011 through D-018. The authoritative field definitions are in `DATA_CATALOGUE.md`; this document describes the shared source/metadata and freshness contract, not UART wire encoding.

## Source Path

Local sensor readings and data received from NMEA 2000 are acquired and interpreted by HALMET. HALMET exposes only normalized data needed for display, storage or calculations over Modbus RTU / RS-485. Display is the master/client; HALMET is slave/server 1. NMEA 2000/CAN, raw N2K telegrams, PGNs, sensor buses, and HALMET internals are not Display data sources.

Confirmed 2026-10-18: HALMET is an independent sister project at `C:\Projekte\SV_MALE\HALMET`, based on official `hatlabs/HALMET-example-firmware`, branch `main`, commit `20d2a944cf4df9d7ca3ad97036b644037d31db67`. Project memories and Git histories remain separate; see [ARCHITECTURE.md](ARCHITECTURE.md) for ownership.

`SIMULATION: SyntheticDataProvider -> AppModel` and `REALDATA: HALMET -> AppModel` use the identical downstream `AppModel -> Model -> UI / history / calculations` path. HALMET owns normalization, validity, age/timestamps, and sensor calibration/filtering. Missing real data stays invalid or unavailable: no tank value is not 0%, no RPM is not 0 U/min, no pressure is not normal pressure, and no wave value is not 0 m. A numeric value alone never establishes validity.

The sole leading wire contract is [HALMET DISPLAY_INTERFACE.md](../../../HALMET/SV_MALE_HALMET/docs/project/DISPLAY_INTERFACE.md): Modbus RTU over 2-wire RS-485, 19200 baud / 8E1, no broadcast commands or custom frame/CRC/ACK structure. Direct TTL and 115200/8N1 are superseded. Register definitions are maintained only there and remain **STATUS: DRAFT – NICHT IMPLEMENTIERUNGSVERBINDLICH**. Existing model fields are normalized application inputs, not agreed register encodings; measurement units, validity, age and field mapping remain to be agreed there. Older UART names below describe existing logical metadata, not a separate wire protocol. Display-to-HALMET requests cover alarm acknowledgement, calibration commands/values, and later explicitly agreed controls; existing local calibration is transitional and remains untouched. Without a real HALMET alarm backend, ALARM_ACK must return REJECTED, never simulated success.

## UTC and Supplied Local Offset

Current normalized inputs are `AppModel.utc_timestamp_ms`, `utc_time_valid`, `local_utc_offset_minutes`, and `local_utc_offset_valid`. Simulation supplies coherent time/position inputs; REALDATA will receive these from HALMET, without direct Display NMEA 2000 decoding. Display calculates local time as UTC plus the supplied offset, including the upstream-defined summer/winter-time offset. Invalid UTC or offset leaves local time unavailable. No longitude approximation or geographic time-zone database is required on Display. Existing solar and moon calculations use the same UTC input; solar calculation also uses the normalized position. The older `system.utc_time` catalogue name does not define a wire field.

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