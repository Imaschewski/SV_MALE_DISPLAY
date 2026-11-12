# SV Malé Display-Projekt

Zielhardware: Waveshare ESP32-S3-Touch-LCD-7B, Touch, 1024×600.

## Firmwareversion

Einzige führende Firmwareversion: [VERSION](VERSION). Builds übernehmen diese
unverändert und erzeugen MAJOR/MINOR/PATCH, Versionsstring sowie den eigenen
7-stelligen Git-Hash mit `-dirty` bei lokalen Änderungen. Ohne Git wird mit
Warnung `unknown` verwendet. Die Buildkennung ist keine Firmwareversion.

Bewusster Versionssprung im jeweiligen Repository:
`python -B scripts\firmware_version.py patch`, entsprechend `minor` oder `major`.
PATCH: kompatibler Fix; MINOR: neue kompatible Funktion (PATCH wird null);
MAJOR: inkompatibler Meilenstein (MINOR und PATCH werden null).
Komponenten liegen wegen des numerischen Metadatenformats bei 0–65535.
Normale Builds erhöhen nichts; das Skript erzeugt keine Commits oder Tags.

SETUP → DIAGNOSE trennt lokale DISPLAY-Version, echte HALMET-Firmware,
Modbus-Protokoll und HALMET-Boot-ID. Bei Linkausfall, fehlenden oder ungültigen
Versionsmetadaten und im SIMULATION-Build ist HALMET-Firmware/Build
„nicht verfügbar“. Ältere HALMET-Firmware ohne optionalen Versionsblock bleibt
kommunikationsfähig. Der einzige Registervertrag bleibt das unten verlinkte
HALMET-Dokument.

Versionstests: `python -B test\test_firmware_version.py` und
`platformio test -e native_modbus` (w64devkit im PATH).

## Installation
1. ZIP entpacken, z. B. nach `C:\SV_Male_Display`.
2. PowerShell im Projektordner öffnen.
3. Ausführen: `powershell -ExecutionPolicy Bypass -File .\install_into_waveshare.ps1 -WaveshareRoot "C:\Pfad\ESP32-S3-Touch-LCD-7B-master"`
4. Projektordner in VS Code öffnen.
5. In PlatformIO **Build** starten.
6. Display über USB-to-UART-Type-C anschließen, COM-Port wählen und **Upload** starten.

## Status
Das Projekt übernimmt die offiziellen Waveshare-Treiber aus der lokalen
Repository-Kopie. Hardwarebestätigter UI-/Backlight-Anker ist `0647158`.
Die Modbus-V2.0-Integration ist softwareseitig gebaut und nativ geprüft;
ihre reale Kommunikation und Bedienung sind noch nicht hardwarebestätigt.

## HALMET-Kommunikation V2.0

Die Integration verwendet standardmäßig `REALDATA`. Mit dem Build-Flag
`SVMALE_SIMULATION` bleibt der bisherige Synthetic-Pfad einschließlich lokaler
RPM-/Motorstunden-NVS-Entwicklungsfunktionen auswählbar. Vorhandene NVS-Werte
werden nicht migriert oder gelöscht. REALDATA verwendet ausschließlich die
autoritativen HALMET-Werte; `*` hinter der Tankkapazität kennzeichnet einen
HALMET-Default, nicht eine vermessene Kapazität.

Einziger Schnittstellenvertrag:
`C:\Projekte\SV_MALE\HALMET\SV_MALE_HALMET\docs\project\DISPLAY_INTERFACE.md`.
eModbus ist auf `v1.7.6.stable` (Commit
`0d9992ca01ea2b7f8fa181aa5672ade32997931a`) festgelegt. UART1 arbeitet mit
19200/8E1, TX GPIO16, RX GPIO15, ohne RTS/DE/RE. Die Stream-Grenze erzwingt
250 ms für die vollständige Antwort; RTU-Framing und CRC bleiben Bibliotheksaufgabe.
Der alte `protocol.cpp`-Platzhalter ist nicht im aktiven HALMET-Pfad.

Alle Befehle laufen zentral über Sitzung und vollständigen Ergebnisschlüssel.
FC16-Annahme ist kein Erfolg. Änderungen zeigen erst nach terminalem HALMET-OK
und autoritativem Readback „BESTÄTIGT“. Ungeklärte Ergebnisse sperren weitere
Writes; ein Neustart führt nicht zur automatischen Wiederholung einer Änderung.
Der separate NVS-Namespace `modbusv2`, Key `session`, speichert ausschließlich
den monotonen Client-Sitzungszähler.
Nur ein fehlender Sitzungsschlüssel startet bei null. Lesefehler oder
Zählererschöpfung sperren Writes; nach fehlgeschlagenem Schreiben/Readback
bleiben weitere Sitzungsvergaben bis zum Neustart mit erneut geprüftem NVS gesperrt.
Ein initiales FC16-Busy-06 ohne zuvor ungewisse Zustellung bedeutet Nichtannahme:
genau ein identischer Retry nach 50 ms, bei erneutem Busy explizite Ablehnung und neue Sitzung beim
nächsten Versuch. Timeout/CRC bleiben dagegen ergebniszuerst zu klären.
Nach zuvor ungewisser Zustellung beweist auch eine Retry-Exception keine
Ablehnung der ursprünglichen Aktion: Abfragen laufen weiter, Writes bleiben gesperrt.
Ein bereits im Resultatblock erkannter HALMET-Bootwechsel verwirft alte
Sitzungs-/Retry-Pfade und erzwingt Metadaten-/Werte-Refresh, niemals automatisches Replay.
Queue-/NVS-/Mutex-Fehler werden seriell protokolliert und sichtbar als
nicht verfügbar behandelt; Start- und Worker-Supervisoren verhindern
unbegrenztes Warten. Ungewisse bereits gestartete Writes werden nicht freigegeben.
Sofortige Register-Refreshs verwenden eigene Fälligkeitsflags, keine
Null-Zeitstempel; reguläre Intervalle bleiben auch beim `millis()`-Wrap wirksam.
UTC-Metadaten tragen Millisekunden, Offset-Metadaten Minuten; bestehende
Einheiten-Enum-Werte und SIMULATION bleiben unverändert.

Die vorhandenen Tankassistenten verwenden bei REALDATA HALMET-BEGIN, CAPTURE,
REPEAT, COMMIT und ABORT, für Diesel und Wasser. Verlassen verwirft nur
ungespeichertes Backend-Staging, sobald ein laufender Befehl geklärt ist.
Alarme aus echten gültigen Snapshots bleiben bei Linkausfall als VERALTET
sichtbar, mit gesperrter Quittierung. Ungültige Daten gelangen nicht als
gültige neue Punkte in die vorhandene RAM-Historie.

Native Prüfung (w64devkit im PATH): `platformio test -e native_modbus`.
Firmware: `platformio run -e waveshare_7b`.
SIMULATION-Build: `platformio run -e waveshare_7b_simulation`.
Dies sind Softwareprüfungen; RS485, Quellen, Kalibrierung, Alarmquittierung
und unveränderte Darstellung müssen anschließend auf Hardware geprüft werden.
