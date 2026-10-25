# Realdaten: offene Anschlussstellen

Zentraler Schalter: `DATA_SOURCE` in `include/data_source.h`; Standard `SIMULATION`.
`REALDATA` aktiviert keinen UART-Empfang. Gemeinsamer Eingang ist `app_model` in
`src/main.cpp`; derselbe Adapter und 1-s-Historienaufruf laufen in beiden Modi.

| Funktion | Benötigter Wert / Definition | Vorhandenes Feld | Erwartete Quelle | Fehlender Baustein |
|---|---|---|---|---|
| Datenempfang | Definierte UART-Nachrichten, Einheiten, Instanzen, Zustandswechsel | `AppModel`, `ValueSource::UartApplication` | HALMET direkt / N2K über HALMET | Verbindliches Protokoll, Parser und Einspeisung in `app_model`; keine Nachrichten erfunden |
| Datenqualität | Alter, Timeout, gemeinsame Zeitbasis, gültig/ungültig/veraltet | `AppValue::metadata()`, `age_ms()` | HALMET direkt / N2K über HALMET | Fristen und Aktualisierung von `ValueValidity::Stale`; keine Altersgrenzen definiert |
| Datum / UTC / AUTO | UTC-Unixzeit in Millisekunden mit Datum, Gültigkeit und laufender Aktualisierung | `AppModel.utc_timestamp_ms`, `utc_time_valid` → gleichnamige `Model`-Felder | N2K über HALMET | HALMET-Nachricht, Zuordnung und Frische-/Ungültigkeitsdefinition fehlen; gemeinsamer Anzeigepfad vorhanden |
| Ortszeit | Gültiger lokaler UTC-Versatz in Minuten einschließlich Sommer-/Winterzeit | `AppModel.local_utc_offset_minutes`, `local_utc_offset_valid` → `Model`; berechnet: `local_timestamp_ms`, `local_time`, `local_time_valid` | N2K über HALMET, z. B. PGN 129033 | HALMET-Nachricht, Offset-Vorzeichen (Ortszeit = UTC + Offset), Aktualisierung bei Zeitumstellung und Ungültigkeitsdefinition festlegen; Berechnung vorhanden |
| HOME-Position | Fixqualität, Alter und Verbindung zur Anzeigefreigabe | `AppModel.position`, `Model.position_valid`, `lat`, `lon`, `n2k` | N2K über HALMET | HOME nutzt bislang N2K-Freigabe; Zähler misst Anzeigeschreiben, nicht Alter eines neuen GPS-Samples |
| Verbindungsstatus | GPS-Fix, N2K-Netzstatus, HALMET-Verbindung und Timeout | `Model.gps`, `n2k`, `halmet`, `halmet_fw` | HALMET direkt / N2K über HALMET | AppModel-Felder und Zuordnung fehlen |
| Wind / Wetter | Wahre Windgeschwindigkeit, TWA/TWD mit eindeutiger Referenz; Außentemperatur, Außenfeuchte, Luftdruck mit vereinbarten Einheiten/Instanzen | Entsprechende `AppModel`-Felder; `Model.meteo_valid` | HALMET direkt / N2K über HALMET | Verbindliches Quellen-/Instanzmapping und Qualitätsübernahme; keine Windberechnung im DISPLAY |
| Böen | Fachlich definierter Böenwert, Gültigkeit, Zeitbasis / Mittelungsfenster | `wind_gust_knots`, `gust`, `METEO_VALID_GUST` | HALMET direkt / N2K über HALMET | Böendefinition und HALMET-Bereitstellung; Historie speichert nur Minutenmaximum angelieferter Böen |
| Tanks | Kalibrierte Prozent- und Literwerte, tatsächliche Kapazität je Tank, Gültigkeit | `diesel_percent`, `diesel_liters`, `freshwater_percent`, `freshwater_liters`; keine Kapazitätsfelder | HALMET direkt / N2K über HALMET | Kapazitätsfelder und Mapping; REALDATA zeigt keine angenommene 150-l-Kapazität |
| Dieselkalibrierung | HALMET-geführter Ablauf, Rohwert, Status, Speichern/Bestätigung | Keine Kalibriermodellfelder | HALMET direkt | Seite ist Platzhalter; Protokoll, Ablauf und HALMET-Persistenz fehlen |
| Frischwasserkalibrierung | HALMET-geführte Rohwertaufnahme, Kurve und Persistenz | Nur UI-lokale `wtRaw`, `wtCal`, `wtCap` | HALMET direkt | `wt_read_raw()` liefert immer false; lokale RAM-Kurve nicht an Tankanzeige angeschlossen; Zuständigkeit nach HALMET verlagern |
| RPM-Kalibrierung | Rohwert vs. bereits kalibrierter Wert, Faktorbesitz und Status | `engine_rpm`, `Model.rpm`; UI-lokaler NVS-Faktor | HALMET direkt / N2K über HALMET | DISPLAY multipliziert weiterhin lokal; doppelte Kalibrierung vermeiden, separat klären |
| Motorstunden | Maßgeblicher Stundenstand, Zuständigkeit und Korrekturaktion | `engine_hours`, `Model.hours`; UI-lokaler NVS-Zähler | HALMET direkt / N2K über HALMET | Anzeige nutzt lokalen Zähler statt gelieferten Stunden; keine Umstellung in diesem Schritt |
| Alarme | Fünf Alarmzustände, Quittierung und Bestätigung, Ereignishistorie | `Model.active`, `muted`; keine entsprechenden `AppModel`-Felder | HALMET direkt | Empfang/Mapping fehlen, Quittiercallback leer, Alarmseite/Historie Platzhalter |
| Wetterhistorie | Zuverlässige fortlaufende gültige Werte und Alter bei Verbindungsausfall | 36-h-RAM-Puffer, `meteo_valid` | HALMET direkt / N2K über HALMET | Frischeprüfung vorgelagert definieren; keine Historie über Reset vorhanden |
| TEST-/Systeminformationen | Reale Firmware-/Diagnoseinformationen statt fester Statusseiten | `Model.halmet_fw` teilweise vorhanden | HALMET direkt | Systemseite enthält weiterhin feste Platzhalter, keine reale Zustandszuordnung |
