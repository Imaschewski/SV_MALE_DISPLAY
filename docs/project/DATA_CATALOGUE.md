# Authoritative Application-Data Catalogue

Status: authoritative logical catalogue under accepted decisions D-014 through D-018. It defines data ownership and meaning, not a wire schema. Do not infer transport framing, hardware mappings, or safety behavior from this document.

## Common Value Contract

Every value carries a semantic field ID, value, canonical unit, validity, transport, origin, source timestamp, local receive timestamp, and optional quality/error code. A zero is an ordinary value only when validity is `Valid` and the remaining metadata is present.

`DataTransport`: `Unknown`, `Local`, `UART`.

`DataOrigin`: `Unknown`, `Real`, `Synthetic`, `Replay`.

Transport answers how data reached the Display. Origin answers what kind of data it is. Examples: synthetic scenario data uses `Local` + `Synthetic`; HALMET data uses `UART` + `Real`; replayed records may use `Local` + `Replay`. Never infer origin from transport.

Source timestamps use UTC Unix milliseconds. Local receive timestamps are recorded separately when the Display accepts a value; their clock basis is OPEN. Age/duration is milliseconds. Whether a source timestamp is absent is represented explicitly and is not replaced with the local receive timestamp.

Validity is `Unavailable`, `Valid`, `Stale`, or `Error`:

- **Valid:** display normally; if origin is Synthetic, show the value in orange and retain the global `TESTDATEN` indicator.
- **Stale:** retain the last value with a visible stale marker and age. Exact transition timeout is OPEN by field category.
- **Unavailable:** show dashes or `NICHT VERFÜGBAR`.
- **Error:** show an explicit error indication and quality/error code when available.
- On UART loss, UART-derived measurements become unavailable according to the configured freshness policy; communication loss is visible. Never clear an already displayed alarm merely because communication stopped.

Shared catalogue display rules used in the tables:

- `I-NA`: for `Unavailable`, show `--` or `NICHT VERFÜGBAR`; for `Error`, show `FEHLER` and the optional quality/error code.
- `I-ST`: retain the last value, mark `VERALTET`, and show its age.
- `H-none`: current value only. `H-series`: retain samples in the centralized `HistoryStore`; size and cadence are OPEN. `H-alarm`: HALMET-owned alarm history, mirrored read-only.
- `D-no`: not editable in the Display. `D-command`: the Display may send a request/command; the owner decides and changes authoritative state. `D-local`: Display-local HMI preference/provider configuration only.

Unless a range is explicitly stated below, valid range is **OPEN**. Physical source mappings, update rates, history sizes, and freshness limits not already specified by accepted decisions are **OPEN**.

## System and Communication

| Semantic field ID | Meaning / value type | Owner; expected real source | Canonical unit | Display format | Valid range | Required | History | Display editable | Invalid display | Stale display | Synthetic coverage |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `system.utc_time` | Current UTC instant; signed 64-bit Unix timestamp | HALMET; authoritative time source/mapping OPEN | Unix ms | UTC clock | OPEN | Required | H-none | D-no | I-NA | I-ST | S1-S11 |
| `system.halmet_online` | HALMET communication availability; state enum | Display-observed from valid HALMET application traffic | none | ONLINE/OFFLINE/FEHLER | OPEN state definition and timeout | Required | H-none | D-no | I-NA | I-ST | S7 |
| `system.uart_link_state` | Local UART communication state; state enum | Display link monitor | none | CONNECTED/VERBINDUNGSVERLUST/FEHLER | OPEN state details | Required | H-none | D-no | I-NA | I-ST | S7 |
| `system.last_valid_message_age` | Age of most recent valid application message; unsigned integer | Display receive monitor | ms | elapsed age | >= 0; overflow policy OPEN | Required | H-none | D-no | I-NA | I-ST | S7 |
| `system.protocol_version` | Application protocol version identifier; string/opaque version | HALMET application message | none | version text | OPEN representation | Required | H-none | D-no | I-NA | I-ST | S1-S11 |
| `system.halmet_firmware_version` | HALMET firmware version; string | HALMET application message | none | version text | OPEN representation | Required | H-none | D-no | I-NA | I-ST | S1-S11 |
| `system.display_firmware_version` | Display firmware version; string | Display build metadata | none | version text | OPEN representation | Required | H-none | D-no | I-NA | I-ST | S1-S11 |
| `system.active_provider_mode` | Selected provider mode; enum | Display application configuration | none | SYNTHETIC/UART/REPLAY | OPEN allowed deployment modes | Required | H-none | D-local | I-NA | I-ST | S1-S11 |
| `system.synthetic_scenario_name` | Active deterministic scenario; string | Display SyntheticDataProvider configuration | none | scenario label and `TESTDATEN` | OPEN name encoding | Optional; present in synthetic mode | H-none | D-local | I-NA | I-ST | S1-S11 |

## HOME

| Semantic field ID | Meaning / value type | Owner; expected real source | Canonical unit | Display format | Valid range | Required | History | Display editable | Invalid display | Stale display | Synthetic coverage |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `navigation.latitude` | Latitude; floating point | HALMET application; physical source mapping OPEN | decimal degrees, WGS84 | configured coordinate format | -90..90 degrees | Required | H-none | D-no | I-NA | I-ST | S1-S7 |
| `navigation.longitude` | Longitude; floating point | HALMET application; physical source mapping OPEN | decimal degrees, WGS84 | configured coordinate format | -180..180 degrees | Required | H-none | D-no | I-NA | I-ST | S1-S7 |
| `navigation.sog` | Speed over ground; floating point | HALMET application; source/mapping OPEN | m/s | knots | OPEN | Required | H-none | D-no | I-NA | I-ST | S1-S4,S7 |
| `navigation.depth` | Water depth; floating point | HALMET application; sensor mapping OPEN | m | m | OPEN | Required | H-none | D-no | I-NA | I-ST | S1-S4,S7 |
| `wind.true_speed` | True wind speed; floating point | HALMET application; source/mapping OPEN | m/s | knots | OPEN | Required | H-none | D-no | I-NA | I-ST | S1-S4,S7 |
| `wind.gust` | True wind gust; floating point | HALMET application; source/mapping OPEN | m/s | knots | OPEN | Required | H-none | D-no | I-NA | I-ST | S1-S4,S7 |
| `wind.true_angle` | True wind angle; floating point | HALMET application; source/mapping OPEN | radians, normalized 0 <= angle < 2*pi | degrees | 0 <= angle < 2*pi | Required | H-none | D-no | I-NA | I-ST | S1-S4,S7 |
| `wind.true_direction` | True wind direction; floating point | HALMET application; source/mapping OPEN | radians, normalized 0 <= angle < 2*pi | degrees | 0 <= angle < 2*pi | Required | H-none | D-no | I-NA | I-ST | S1-S4,S7 |

## MOTOR

| Semantic field ID | Meaning / value type | Owner; expected real source | Canonical unit | Display format | Valid range | Required | History | Display editable | Invalid display | Stale display | Synthetic coverage |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `engine.rpm` | Engine rotational speed; floating point | HALMET application; signal/sensor mapping OPEN | rpm | rpm | OPEN | Required | H-none | D-no | I-NA | I-ST | S8-S9 |
| `engine.operating_time` | Total engine operating duration; integer/floating point | HALMET application; counter mapping OPEN | s | decimal hours | OPEN | Required | H-none | D-no | I-NA | I-ST | S8-S9 |
| `tank.diesel.level_ratio` | Diesel tank fill ratio; floating point | HALMET application; tank sensor mapping OPEN | ratio 0.0..1.0 | percent | 0.0..1.0 | Required | H-none | D-no | I-NA | I-ST | S8-S10 |
| `tank.diesel.volume` | Diesel volume; floating point | HALMET application; source/capacity mapping OPEN | m^3 | litres | >= 0; capacity bound OPEN | Required | H-none | D-no | I-NA | I-ST | S8-S10 |
| `alarm.engine_temperature` | Engine-temperature alarm state; AlarmViewModel reference/state | HALMET alarm authority; exact alarm definition OPEN | none | alarm category/state | OPEN | Required | H-alarm | D-command only for acknowledgement request | I-NA | I-ST; never clear on link loss | S5-S9; alarm stimulus OPEN |
| `engine.exhaust_temperature` | Exhaust temperature; floating point | HALMET application; sensor mapping OPEN | K | degrees C | OPEN | Required | H-none | D-no | I-NA | I-ST | S8-S9 |
| `alarm.exhaust_temperature` | Exhaust-temperature alarm state; AlarmViewModel reference/state | HALMET alarm authority; exact alarm definition OPEN | none | alarm category/state | OPEN | Required | H-alarm | D-command only for acknowledgement request | I-NA | I-ST; never clear on link loss | S5-S9; alarm stimulus OPEN |
| `alarm.oil_pressure` | Oil-pressure alarm state; AlarmViewModel reference/state | HALMET alarm authority; exact alarm definition OPEN | none | alarm category/state | OPEN | Required | H-alarm | D-command only for acknowledgement request | I-NA | I-ST; never clear on link loss | S5-S9; alarm stimulus OPEN |
| `engine.rpm_signal_validity` | Validity of RPM signal; validity enum | HALMET application; signal definition OPEN | none | signal-validity indicator | OPEN state details | Required | H-none | D-no | I-NA | I-ST | S5,S6,S8,S9 |

The existing accepted MOTOR placeholder appearance is unchanged by this catalogue. Capacity and alarm semantics remain OPEN until defined by the application-data contract.
Diesel level and volume IDs repeated in MOTOR and TANKS refer to the same canonical application values, not separate measurements.

## TANKS

| Semantic field ID | Meaning / value type | Owner; expected real source | Canonical unit | Display format | Valid range | Required | History | Display editable | Invalid display | Stale display | Synthetic coverage |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `tank.diesel.level_ratio` | Diesel tank fill ratio; floating point | HALMET application; tank sensor mapping OPEN | ratio 0.0..1.0 | percent | 0.0..1.0 | Required | H-series `graph.diesel_level`; capacity OPEN | D-no | I-NA | I-ST | S1-S2,S5,S6,S10 |
| `tank.diesel.volume` | Diesel volume; floating point | HALMET application; source/capacity mapping OPEN | m^3 | litres | OPEN | Required | H-none | D-no | I-NA | I-ST | S1-S2,S5,S6,S10 |
| `tank.diesel.capacity` | Diesel tank capacity; floating point | HALMET application/configuration; source OPEN | m^3 | litres | OPEN | Required | H-none | D-no | I-NA | I-ST | S1-S2,S5,S6,S10 |
| `tank.freshwater.level_ratio` | Freshwater tank fill ratio; floating point | HALMET application; tank sensor mapping OPEN | ratio 0.0..1.0 | percent | 0.0..1.0 | Required | H-series `graph.freshwater_level`; capacity OPEN | D-no | I-NA | I-ST | S1-S2,S5,S6,S11 |
| `tank.freshwater.volume` | Freshwater volume; floating point | HALMET application; source/capacity mapping OPEN | m^3 | litres | OPEN | Required | H-none | D-no | I-NA | I-ST | S1-S2,S5,S6,S11 |
| `tank.freshwater.capacity` | Freshwater tank capacity; floating point | HALMET application/configuration; source OPEN | m^3 | litres | OPEN | Required | H-none | D-no | I-NA | I-ST | S1-S2,S5,S6,S11 |

## WEATHER

| Semantic field ID | Meaning / value type | Owner; expected real source | Canonical unit | Display format | Valid range | Required | History | Display editable | Invalid display | Stale display | Synthetic coverage |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `environment.outside_temperature` | Outside air temperature; floating point | HALMET application; sensor mapping OPEN | K | degrees C | OPEN | Required | H-series `graph.outside_temperature`; capacity OPEN | D-no | I-NA | I-ST | S1-S7 |
| `environment.relative_humidity` | Relative humidity; floating point | HALMET application; sensor mapping OPEN | ratio 0.0..1.0 | percent | 0.0..1.0 | Required | H-series `graph.humidity`; capacity OPEN | D-no | I-NA | I-ST | S1-S7 |
| `environment.pressure` | Atmospheric pressure; floating point | HALMET application; sensor mapping OPEN | Pa | hPa | OPEN | Required | H-series `graph.pressure`; capacity OPEN | D-no | I-NA | I-ST | S1-S7 |
| `environment.pressure_change_3h` | Pressure delta over 3 hours; floating point | HALMET application data; exact derivation/window implementation OPEN | Pa | hPa | OPEN | Required | H-none; input history window OPEN | D-no | I-NA | I-ST | S1-S3,S6 |
| `environment.temperature_change_3h` | Temperature delta over 3 hours; floating point | HALMET application data; exact derivation/window implementation OPEN | K delta | degrees C delta | OPEN | Required | H-none; input history window OPEN | D-no | I-NA | I-ST | S1-S3,S6 |
| `wind.true_speed_history_1h` | Timestamped true-wind-speed samples over one hour | HALMET application; sampling/source mapping OPEN | m/s | knots | Sample range OPEN | Required | H-series; fixed capacity/rate OPEN | D-no | I-NA | I-ST | S1-S4,S6 |
| `wind.true_direction_history_1h` | Timestamped true-wind-direction samples over one hour | HALMET application; sampling/source mapping OPEN | radians, normalized 0 <= angle < 2*pi | degrees | 0 <= angle < 2*pi | Required | H-series; fixed capacity/rate OPEN | D-no | I-NA | I-ST | S1-S4,S6 |
| `wind.gust` | True wind gust; floating point | HALMET application; source/mapping OPEN | m/s | knots | OPEN | Required | H-none | D-no | I-NA | I-ST | S1-S4,S6 |
| `weather.hint_classification` | Non-safety weather-guidance classification; enum | Display guidance derived from catalogue values unless a later decision assigns a source; classification/rules OPEN | none | configured guidance label | OPEN | Optional | H-none | D-no | I-NA | I-ST | S1-S4,S6 |

Weather hints are display guidance, never safety alarms. Classification names and thresholds remain OPEN; do not reuse alarm authority or invent thresholds.

## GRAPHS

Each graph field is a reference to the corresponding value's samples in the centralized HistoryStore, not an embedded array.

| Semantic field ID | Meaning / value type | Owner; expected real source | Canonical unit | Display format | Valid range | Required | History | Display editable | Invalid display | Stale display | Synthetic coverage |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `graph.pressure` | Timestamped atmospheric-pressure series | HALMET application | Pa | hPa | OPEN | Required | H-series; capacity/rate OPEN | D-no | I-NA | I-ST | S1-S4,S6 |
| `graph.outside_temperature` | Timestamped outside-temperature series | HALMET application | K | degrees C | OPEN | Required | H-series; capacity/rate OPEN | D-no | I-NA | I-ST | S1-S4,S6 |
| `graph.humidity` | Timestamped relative-humidity series | HALMET application | ratio 0.0..1.0 | percent | 0.0..1.0 | Required | H-series; capacity/rate OPEN | D-no | I-NA | I-ST | S1-S4,S6 |
| `graph.true_wind_speed` | Timestamped true-wind-speed series | HALMET application | m/s | knots | OPEN | Required | H-series; capacity/rate OPEN | D-no | I-NA | I-ST | S1-S4,S6 |
| `graph.true_wind_direction` | Timestamped true-wind-direction series | HALMET application | radians, normalized 0 <= angle < 2*pi | degrees | 0 <= angle < 2*pi | Required | H-series; capacity/rate OPEN | D-no | I-NA | I-ST | S1-S4,S6 |
| `graph.engine_rpm` | Timestamped engine-RPM series | HALMET application | rpm | rpm | OPEN | Required | H-series; capacity/rate OPEN | D-no | I-NA | I-ST | S8-S9 |
| `graph.diesel_level` | Timestamped diesel-level-ratio series | HALMET application | ratio 0.0..1.0 | percent | 0.0..1.0 | Required | H-series; capacity/rate OPEN | D-no | I-NA | I-ST | S8-S10 |
| `graph.freshwater_level` | Timestamped freshwater-level-ratio series | HALMET application | ratio 0.0..1.0 | percent | 0.0..1.0 | Required | H-series; capacity/rate OPEN | D-no | I-NA | I-ST | S8-S9,S11 |

## ALARMS: Read-Only AlarmViewModel (D-018)

Each alarm entry is a HALMET-owned record mirrored by Display. HALMET sequence/revision identifies updates. Display acknowledgement is only a command request; it does not mutate, clear, or terminate the AlarmViewModel locally. The exact command/result contract remains OPEN.

| Semantic field ID | Meaning / value type | Owner; expected real source | Canonical unit | Display format | Valid range | Required | History | Display editable | Invalid display | Stale display | Synthetic coverage |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `alarm.id` | Stable alarm identifier; opaque ID | HALMET | none | alarm label/key | OPEN ID namespace | Required per entry | H-alarm | D-no | I-NA | I-ST; never clear on link loss | No synthetic authority; isolated view-test only OPEN |
| `alarm.type` | Alarm kind; enum | HALMET | none | configured alarm text | OPEN enumeration | Required per entry | H-alarm | D-no | I-NA | I-ST; never clear on link loss | No synthetic authority; isolated view-test only OPEN |
| `alarm.severity` | Severity category; enum | HALMET | none | configured display color category | OPEN enumeration/mapping | Required per entry | H-alarm | D-no | I-NA | I-ST; never clear on link loss | No synthetic authority; isolated view-test only OPEN |
| `alarm.state` | HALMET alarm state; enum | HALMET | none | active/cleared state per approved display mapping | OPEN enumeration | Required per entry | H-alarm | D-command only for acknowledgement request; state read-only | I-NA | I-ST; never clear on link loss | No synthetic authority; isolated view-test only OPEN |
| `alarm.active_since` | Time alarm became active; timestamp | HALMET | UTC Unix ms | configured date/time | OPEN | Required when active | H-alarm | D-no | I-NA | I-ST; never clear on link loss | No synthetic authority; isolated view-test only OPEN |
| `alarm.acknowledged` | HALMET-recorded acknowledgement status; boolean | HALMET | none | acknowledged/unacknowledged | true/false | Required per entry | H-alarm | D-command sends request only | I-NA | I-ST; never clear on link loss | No synthetic authority; isolated view-test only OPEN |
| `alarm.acknowledged_at` | Time HALMET recorded acknowledgement; optional timestamp | HALMET | UTC Unix ms | configured date/time | OPEN | Optional | H-alarm | D-no | I-NA | I-ST; never clear on link loss | No synthetic authority; isolated view-test only OPEN |
| `alarm.sequence` | HALMET alarm revision/sequence; integer | HALMET | none | diagnostics only unless specified | OPEN width/wrap policy | Required per update | H-alarm | D-no | I-NA | I-ST; never clear on link loss | No synthetic authority; isolated view-test only OPEN |
| `alarm.display_text` | HALMET-provided or catalogue-mapped display text; string | HALMET application/catalogue mapping; ownership/encoding OPEN | none | localized alarm text | OPEN | Required per entry | H-alarm | D-no | I-NA | I-ST; never clear on link loss | No synthetic authority; isolated view-test only OPEN |
| `alarm.display_color_category` | Severity color category; enum | HALMET severity plus Display presentation mapping | none | configured color | OPEN categories/mapping | Required per entry | H-alarm | D-no | I-NA | I-ST; never clear on link loss | No synthetic authority; isolated view-test only OPEN |

## Synthetic Scenario Catalogue

All scenarios are deterministic, named, and populate the same semantic fields and metadata contract as real application data. Scenario values must be reproducible; uncontrolled random values are prohibited. Scenario value ranges remain OPEN until separately specified.

| ID | Scenario | Catalogue coverage |
| --- | --- | --- |
| S1 | Harbour calm | Time, position, SOG/depth, wind, environment, graph series, tanks |
| S2 | Normal cruise | Navigation, wind, environment, engine, tanks, graph series |
| S3 | Weather deterioration | Pressure/temperature changes, wind histories, gust, guidance classification |
| S4 | Strong wind and gusts | True wind, gust, direction history, guidance classification |
| S5 | Individual sensor unavailable | Selected sensor field becomes Unavailable; unrelated fields remain deterministic |
| S6 | Stale data | Selected field retains its last value with Stale validity and age |
| S7 | UART communication loss | UART-derived measurements become Unavailable by freshness policy; alarm view is retained |
| S8 | Engine running | RPM, operating time, diesel, engine graph |
| S9 | Engine stopped | RPM/operating-time state and engine graph |
| S10 | Low diesel | Diesel level, volume, and diesel history |
| S11 | Low freshwater | Freshwater level, volume, and freshwater history |

Alarm safety scenarios are not defined here; synthetic alarm stimuli require a separate explicit safety review and must never actuate a horn or mutate authoritative alarm state.