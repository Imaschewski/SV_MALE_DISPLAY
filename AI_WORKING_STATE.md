# AI_WORKING_STATE.md

## Verbindlicher Arbeitsanker

Vor jeder weiteren Änderung vollständig lesen. Keine neue Architektur oder Komplett-Neuerzeugung ohne ausdrückliche Freigabe.

## Clean Freeze / Hardware-Meilenstein 2026-11-21

- Nutzerbestätigter Stand; dieser Abschnitt hat Vorrang vor widersprechenden
  älteren Angaben. Git-Ausgangsanker: `c92fd91` (Firmwarediagnose/HOME/AUTO-Off).
- HALMET ↔ DISPLAY: Modbus RTU / RS-485 real bestätigt; DISPLAY Master/Client,
  HALMET Slave/Server Adresse 1, 19200 Baud, 8E1. HALMET-Erkennung funktioniert.
- Reale BME280-Temperatur, -Luftfeuchtigkeit und -Luftdruck von HALMET sind
  am DISPLAY sichtbar. Alleinige Quelle ist der lokale HALMET-BME280;
  HALMET gibt die Werte zusätzlich auf NMEA 2000 aus.
- Getrennte Firmwarediagnose DISPLAY/HALMET v1.0.0 hardwarebestätigt;
  Protokollversion und Boot-ID bleiben eigenständige Informationen.
- AUTO-Off nach 3 Minuten vollständig AUS, zuvor HOME mit eingeklappter
  linker Leiste; erster Wake-Touch weckt nur und löst keine UI-Aktion aus.
  Hardwarebestätigt; WLAN und Bluetooth/BLE werden nicht gestartet.
- Bilgenalarm über HALMET → Modbus → DISPLAY real hardwarebestätigt.
  HALMET-Quittiertaster, GPIO13 / FR120N-Tasterbeleuchtung und
  GPIO14 / FR120N-Summer ebenfalls real bestätigt. Mehrfachalarmbackend
  vorhanden; Rauch und andere nur simulativ geprüfte Alarmwege sind
  ausdrücklich NICHT real hardwareverifiziert.
- Aktiver Alarm und Hornquittierung sind getrennte Zustände: ACK beendet
  keinen aktiven Alarm, er bleibt sichtbar. Neue Alarme nach Quittierung
  sind wieder unquittiert; Mehrfachalarm bleibt erhalten.
- Nutzer hat die bestehenden funktionalen Alarm-ACK-/UI-Änderungen für
  diesen Freeze ausdrücklich hardwarebestätigt: konkrete Quittierungstexte,
  vollständige Mehrfachalarm-Zeilen und priorisierte autoritative
  HALMET-ACK-Rücklesung. Keine lokale Fake-Quittierung.
- Sporadischer Schwarzbildfehler: **OFFEN / SICHERHEITSKRITISCH /
  NOCH NICHT URSÄCHLICH GEKLÄRT**. Keine Behauptung einer Behebung.
  Temporäre Serial-/IO2-/LVGL-Diagnose einschließlich Diagnose-Task und
  Diagnose-Ringspeicher ist keine Produktivfunktion und bleibt uncommittet;
  Diagnoseanteile werden auch in gemischten Dateien nicht mitgesichert.
- Nur Dokumentationsabgleich und getrennte Freeze-Commits bestätigter
  Produktivanteile; keine neuen Codeänderungen, Builds, Tests, Uploads,
  Flashs oder Pushes. Bestehende Arbeitskopien bleiben vollständig erhalten.

## Hardware-Meilenstein / Freeze 2026-11-12

- Nutzerbestätigte Hardwareabnahme: DISPLAY-Firmware v1.0.0 wird korrekt angezeigt.
- AUTO nach 3 Minuten: HOME-Vollansicht mit eingeklappter linker Leiste,
  danach Backlight vollständig AUS. Erster Wake-Touch stellt nur die Anzeige
  wieder her und löst keine UI-Aktion aus.
- WLAN/Bluetooth/BLE werden nicht gestartet.
- HALMET-Firmware v1.0.0 wird real über Modbus RTU / RS-485 angezeigt;
  die reale Verbindung funktioniert. DISPLAY- und HALMET-Firmwareversion
  werden getrennt angezeigt; Modbus-Protokollversion und HALMET-Boot-ID
  bleiben eigenständige Diagnoseinformationen.
- Einziger Metadatenvertrag:
  [HALMET DISPLAY_INTERFACE.md](../HALMET/SV_MALE_HALMET/docs/project/DISPLAY_INTERFACE.md).
- Beide Firmwareversionen bleiben v1.0.0; getrennte Repositories.
  Dieser Freeze dokumentiert die Nutzerabnahme ohne erneute Tests, Builds,
  Flash oder Push und bestätigt keine weiteren Sensor-/Alarmfunktionen.
  Er ersetzt insbesondere die ältere AUTO-Dimm-/Touch-Baseline und Aussagen
  zur noch nicht bestätigten realen HALMET-Verbindung.

## Historischer Software-Freeze Modbus V2.0 (2026-11-08)

- Modbus-V2.0-Master und REALDATA-Anbindung einschließlich Befehls-/Kalibrierpfaden implementiert; SIMULATION bleibt getrennt verfügbar.
- DISPLAY: 38/38 Modbus-Tests und 15/15 Regressionstests bestanden; REALDATA `waveshare_7b` und `waveshare_7b_simulation` Build SUCCESS.
- HALMET: 60/60 native Tests bestanden; `halmet_espidf` Build SUCCESS. Projektübergreifender V2.0-Vertragsabgleich bestanden.
- Führender Vertrag: [HALMET DISPLAY_INTERFACE.md](../HALMET/SV_MALE_HALMET/docs/project/DISPLAY_INTERFACE.md), FINAL V2.0. Ältere Aussagen zu DRAFT, fehlender Implementierung und GPIO32/DE-RE sind überholt; HALMET verwendet GPIO17 TX / GPIO16 RX ohne DE/RE-GPIO.
- V2.0 ist softwarevalidiert, noch NICHT hardwarebestätigt. Reale RS485-End-to-End-Abnahme einschließlich Ausfall/Wiederkehr, Neustart, realen Sensorwerten und Kalibrier-/Persistenzverhalten steht aus.
- Fehlende reale Quellen bleiben UNAVAILABLE: SOG, Tiefe, numerische Abgastemperatur, vollständiger Alarmbackend und fehlende Windreferenzen. Keine Ersatzwerte oder simulierte erfolgreiche Alarmquittierung.
- Hardware-TODOs bleiben offen, insbesondere PE-Herstellerklärung, Sensorpegel/Polarität, reale Tankgeber und N2K-Quellen. PE nicht mit HALMET TTL-GND verbinden.
- Hardwarebestätigter UI-/Backlight-Anker bleibt `0647158`; dessen TESTDATEN-Abnahme bestätigt keine reale HALMET-Datenübertragung. Dieser Freeze sichert Software, keine Hardwareabnahme.

## Historischer hardwarebestätigter Stand bis 2026-11-07

Für Seegang gilt der hardwarebestätigte Meilenstein vom 2026-11-07 am Ende dieser Datei; für AUTO-Off, Wake und Firmwarediagnose hat der Freeze 2026-11-12 oben Vorrang. Ältere Meilensteine bleiben historische Nachweise.

- Projekt: Waveshare ESP32-S3-Touch-LCD-7B, 1024 × 600, LVGL 9.2.2.
- Display, Touch, Upload, USB-UART und LVGL funktionieren auf echter Hardware.
- PlatformIO-Umgebung: `waveshare_7b`.
- Flashen über USB TO UART, Schalter UART1.
- Backlight-PWM ist active-low: PWM 0 bedeutet maximale Helligkeit.
- Hauptnavigation und Untermenü-Grundgerüst funktionieren.
- Kacheln und Fenster sind scharfkantig.
- Burger-Menü befindet sich links oben.
- Das Burger-Menü kann ein- und ausgeblendet werden; der Hauptbildschirm nutzt den freien Bereich links.
- Das Schubladen-Menü rechts auf dem HOME-Screen enthält die vier Informationskacheln, fährt nach rechts aus und wurde auf Hardware getestet und akzeptiert.
- GPS, N2K und HALMET sind in der Statusleiste sichtbar; offline wird grau dargestellt.
- Latin-Sonderzeichen funktionieren jetzt sichtbar auf Hardware: insbesondere `é`, `ä`, `ü`.
- ASCII bleibt im bisherigen LVGL-Montserrat-Stil.
- Zusätzliche Sonderzeichen kommen über `src/sv_latin_fonts.c`.
- Auf der hardwarebestätigten Basis `7d1702e` zeigt MOTOR Drehzahl/Maschinenstunden, Dieseltank und weitere Motordaten als akzeptierte Platzhalter.

## Hardware-Meilenstein 2026-10-02

- Current iteration: `HARDWARE_ACCEPTED`.
- Nutzerbestätigung: `ACCEPTED ON HARDWARE`.
- Der deterministische `SyntheticDataProvider` zeigt orange TESTDATEN auf HOME, MOTOR und TANKS.
- Start, sichtbare Synthetic-Daten und Menüwechsel zwischen Seiten wurden vom Nutzer auf Hardware bestätigt; Menüwechsel verursachen keinen Neustart mehr.
- Die Synthetic-Abdeckung weiterer vorgesehener Seiten ist unvollständig; siehe `docs/project/KNOWN_BUGS.md`.
- Keine HALMET-, UART- oder NMEA-2000-Integration begonnen.

## Hardware-Meilenstein Statusleiste 2026-10-04

- Nutzerbestätigung: `ACCEPTED ON HARDWARE`.
- Das N2K-Netzwerksymbol wird als Text `N2K` angezeigt; die bestehende Statuslogik bleibt unverändert.
- `Local Time` steht vor der bestehenden Lokalzeitanzeige.
- Statusleistenänderung ist auf Hardware akzeptiert; keine übrige Seiten-, Menü- oder Datenlogik geändert.

## Wiederhergestellter Hardwarestand 2026-10-04

- Nutzerbestätigung: Der wiederhergestellte Stand wurde auf Hardware geprüft und akzeptiert.
- Display startet ohne weißen Bildschirm; orange Synthetic-Daten und `TESTDATEN` sind sichtbar.
- Burger-Menü reagiert, lässt sich ein-/ausblenden und das Hauptbildschirm-Layout passt sich an.
- Alle Menü-Screens lassen sich ohne Absturz öffnen.
- Schubladen-Menü funktioniert; im eingeklappten Zustand bleibt nur der Schubladen-Griff sichtbar.
- Statusleiste zeigt `N2K` statt Netzwerksymbol und `Local Time` vor der Ortszeit.
- Latitude wird ohne abschließendes Komma angezeigt.
- Tiefenwarnung, TWS-Beaufort-Zeile und TWD-Kompassabkürzung funktionieren.
- Kein UART-, HALMET- oder NMEA-2000-Integrationsschritt ist damit begonnen.

## Offene HOME- und Demo-Punkte

- GELÖST (Nutzerbestätigung): HOME-Koordinaten sind direkt nach Reset sichtbar. Ursache war Breite 0 von `mainc` beim Start; behoben in `set_menu_visible()` (Breite aus Layout-Konstanten statt aus `rightc`-Koordinaten).
- GELÖST (Nutzerbestätigung): Latitude ohne abschließendes Komma; HOME-Layout unverändert.
- HOME-Koordinatenschrift bleibt bewusst unverändert (Montserrat 48). Nicht wieder aufgreifen, außer auf ausdrückliche Anforderung.
- Die Fünf-Minuten-Inaktivitätsrückkehr ist nicht als implementiert/verifiziert bestätigt.
- Synthetic-Datenabdeckung ist auf einigen vorgesehenen Screens unvollständig.

## Verworfener HOME-Versuch

- Ein kombinierter HOME-Startup-/Reihenfolge-/Font-Transform-Versuch verursachte einen weißen Bildschirm und wurde zurückgenommen.
- Objekt-Transform-Skalierung nicht wiederholen.
- HOME-Startup-Reparatur, Fontvergrößerung und Inaktivitätslogik nicht in einer Iteration kombinieren.
- HOME-Konstruktion nicht umordnen, bevor die konkrete Ursache belegt ist.

## Nächste UI-Arbeitsreihenfolge

Für visuelle UI-Änderungen jeweils getrennt: vorhandene HOME-Koordinaten direkt nach Reset sichtbar machen; danach Fontvergrößerung sicher behandeln; anschließend Inaktivitätsrückkehr umsetzen und prüfen. Je Iteration: Code ändern, Build, Upload, Hardwaretest, stoppen.

## Aktueller Git-Anker

- Jüngster bereits committeter Hardwareanker: `c92fd91`,
  `feat: add firmware diagnostics and home auto-off`, Meilenstein 2026-11-12.
- Neuere bestätigte Alarm-/Hardwareintegration wird mit dem Clean Freeze
  2026-11-21 oben dokumentiert und ohne temporäre Schwarzbilddiagnose gesichert.
- `0647158`, `feat: finalize sea state UI and backlight behavior`,
  bleibt der frühere bestätigte Seegang-/Umgebung-/Roll-Anker.
- Git-Ausgangspunkt dieser Iterationen: `6eca077`; vorheriger hardwarebestätigter Checkpoint: `0cd89bf`.
- `7d1702e` (`Update HOME layout and N2K coordinate display`) bleibt ein früherer hardwarebestätigter HOME-Anker, nicht die aktuelle Gesamtbasis.
- `3f22ebc` bleibt als früherer, supersedierter Git-Anker in der Historie erhalten.

## Relevante frühere Git-Anker

- `3f22ebc` – Add right-side instrument drawer (frühere Basis, durch `7d1702e` supersediert)
- `21aeb0f` – UI navigation and submenu framework
- `b20b21b` – Add Latin-1 font support

## Akzeptierter HOME-Stand in `7d1702e`

- Erste Zeile: `SV Malé     call sign DJ5057`.
- Darunter Latitude zuerst, danach Longitude.
- Koordinaten so groß wie möglich ohne Abschneiden anzeigen.
- `m.n2k` entscheidet über die Verfügbarkeit; bei `false` beide Koordinaten als Striche anzeigen.

Diese HOME-Anforderungen sind im akzeptierten Baseline-Commit umgesetzt; sie sind keine offene nächste Iteration.

## Geschützte DAY-Optik (visuelle Baseline)

Die aktuelle DAY-Optik ist akzeptiert und die geschützte visuelle Baseline für alle künftigen DAY/NIGHT-Arbeiten. Sie muss visuell identisch bleiben.

### Zentrale Farbkonstanten (`src/ui.cpp`, namespace `svmale`)

| Konstante | Wert | Verwendung |
|---|---|---|
| `COLOR_BG` | `0x071018` | Bildschirm- und Hauptbereich-Hintergrund |
| `COLOR_PANEL` | `0x0D1B24` | Panels, inaktive Kacheln und Buttons, Schublade, Menü |
| `COLOR_TOP` | `0x0C2737` | Statusleiste, Burger-Button |
| `COLOR_BORDER` | `0x31414C` | alle 1-px-Rahmen |
| `COLOR_TEXT` | `0xF5F8FA` | Haupttext und Werte |
| `COLOR_MUTED` | `0x66747D` | Überschriften, Labels, offline, Schubladen-Griff |
| `COLOR_ACTIVE` | `0x103A55` | gewählte Navigations-, Tab- und Modus-Kachel |
| `COLOR_ONLINE` | `0x31C76A` | GPS, N2K, HALMET online |
| `COLOR_TEST_DATA` | `0xF2A03D` | TESTDATEN und synthetische Werte |

Warnfarben (derzeit fest im Code): Rot `0xC62828` (Tiefenwarnung, Alarm-Overlay, Feuer/Abgas/Motortemperatur), Amber `0xE69F00` (Öldruck), Blau `0x087CC4` (Bilge).

### Gemeinsame Style-Helfer (nicht ohne ausdrückliche Freigabe ändern)

`square()`, `style_panel()`, `mklabel()`, `mkbutton()`, `with_latin()`, `update_nav_selection()`, `update_settings_tab_selection()`, `update_backlight_mode_selection()`, `update_status_indicators()`, `update_time_display()`, `update_page_values()`.

### Eingefrorene DAY-Merkmale

Geometrie, Positionen, Abmessungen, Schriften (Montserrat 18/22/24/32/48 mit Latin-Fallback), Abstände, Rahmen und Linienbreiten (1 px, HALMET-Symbol 2 px), eckiger Stil (Radius 0, kein Schatten) und Inhalte.

### Verbindliche Regeln für NIGHT

1. NIGHT wird aus DAY über eine zentrale Farbzuordnung abgeleitet.
2. NIGHT darf nur UI-Farben und die Displayhelligkeit ändern.
3. NIGHT darf nicht ändern: Geometrie, Positionen, Abmessungen, Schriften, Abstände, Rahmen/Linienbreiten, eckigen Stil, Inhalte, Callbacks, Navigation, Verhalten.
4. Sicherheits- und Warnfarben bleiben in DAY und NIGHT identisch: rote Tiefenwarnung, rote Alarme, Amber für Öldruck, Blau für Bilge.
5. TESTDATEN und synthetische Werte bleiben in DAY und NIGHT orange.
6. AUTOMATISCH wählt später zwischen DAY und NIGHT und ist kein drittes visuelles Thema.
7. Kein `COLOR_*`-Wert und kein gemeinsamer Style-Helfer wird beim Festhalten dieser Baseline geändert.

### Offen

- Der aktive LVGL-Default-Theme-Einfluss (Pressed-/Fokus-Stile) ist nicht geprüft.
- Die fest codierten Warnfarben liegen noch nicht in zentralen Konstanten.
- HELLIGKEIT- und Tag/Nacht-Helligkeitswerte sind nur visuell; AUTO unter DARSTELLUNG ist ohne Funktion.

## Hardware-akzeptierte DAY/NIGHT-Darstellung

Nutzerbestätigung: `ACCEPTED ON HARDWARE`.

- DAY-Baseline akzeptiert (unverändert, siehe oben).
- NIGHT-Palette B akzeptiert: `NIGHT_BG 0x060000`, `NIGHT_PANEL 0x100202`, `NIGHT_TOP 0x170303`, `NIGHT_BORDER 0x421010`, `NIGHT_TEXT 0xC84432`, `NIGHT_MUTED 0x7E2A22`, `NIGHT_ACTIVE 0x58100C`, `NIGHT_ONLINE 0xAA3E2E`, `NIGHT_OFFLINE 0x421010`.
- Zentrale Umschaltung in `src/ui.cpp`: `THEME_MAP`, `theme()`, `themed()`, `apply_theme()`; kein doppelter Seitencode.
- TESTDATEN und synthetische Werte bleiben in DAY und NIGHT orange (`0xF2A03D`).
- Alarmfarben bleiben unverändert (Rot, Amber, Blau; Alarmtext in DAY-Farben).
- TAG/NACHT ändern ausschließlich Farben, niemals die Helligkeit.
- SETUP → DISPLAY → HELLIGKEIT ist die einzige Helligkeitssteuerung.
- DARSTELLUNG: `[ TAG ] [ NACHT ] [ AUTO ]`. AUTO ist kein drittes Thema und wählt später TAG oder NACHT; derzeit ohne Funktion.
- MODUS: `[ IMMER AN ] [ AUTOMATISCH AUS ]`; seit dem Meilenstein 2026-11-07 dimmt AUTOMATISCH AUS nach 3 Minuten auf 10 %, statt vollständig auszuschalten.
- DAY und NIGHT nutzen identische Geometrie, Positionen, Abmessungen, Schriften, Abstände und Rahmen.
- Keine Persistenz: nach Reset ist TAG aktiv.

### HELLIGKEIT-Test (Hardware bestätigt 2026-10-06)

- DISPLAY-Abschnitte HELLIGKEIT, MODUS und DARSTELLUNG akzeptiert.
- PWM-Richtung auf Hardware verifiziert (active-low): `pwm = 97 - (percent * 97 / 100)`; 100 % = maximale Helligkeit (PWM 0), Minus dunkler, Plus heller, 10 % bleibt sichtbar und nutzbar.
- Schritt 10 %, Bereich 10–100 %, IO2 bleibt immer aktiv, kein 0 %.
- Umsetzung: `backlight_test_pwm()` in `backlight.cpp/.h`, Aufruf aus den `-`/`+`-Callbacks in `ui.cpp`. Die temporären Textanzeigen (`HELLIGKEIT: XX %`, `PWM: YY`) sind entfernt; der Wert steht nur zwischen den Tasten.
- Helligkeit und Darstellung sind dauerhaft getrennte Belange: TAG, NACHT und AUTO unter DARSTELLUNG ändern die Helligkeit nie. Der Backlight-MODUS verwendet die Benutzerhelligkeit und die hardwarebestätigte AUTO-Dimmung vom 2026-11-07.
- Offen: Benutzerhelligkeit ist noch nicht in NVS persistiert (nach Reset 100 %); die Funktion heißt weiterhin `backlight_test_pwm`. Seit 2026-11-07 merkt der Backlight-Code den darüber eingestellten Wert für Moduswechsel, Touch-Rückkehr und Alarmende.

## Hardware-akzeptierte MOTOR- und TANKS-Screens (Baseline, 2026-10-07)

Nutzerbestätigung: `ACCEPTED ON HARDWARE`. Nur UI in `src/ui.cpp` (`show_motor()`, `show_tanks()`, `build_tank()`, `update_tank()`, `update_page_values()`, `style_rpm_gauge()`); nicht neu gestalten. Änderungen nur nach ausdrücklicher Freigabe.

### MOTOR – Drehzahlanzeige (links, ca. zwei Drittel des Screens)

- Großes analoges Rundinstrument (LVGL Scale, ca. 400 px), kreisförmige Erscheinung, kein rechteckiger Rahmen.
- Sichtbare Nadel mit Nabe.
- Skala 0–3000 U/min, 270°, Hauptmarken alle 500 mit Beschriftung 0, 500 … 3000, Nebenmarken alle 100.
- Beschriftungen liegen außerhalb des Tick-Rings und verdecken keine Marken.
- Digitaler RPM-Wert in der Mitte, darunter `U/min` und Maschinenstunden.
- Datenquelle unverändert: `m.rpm`, `m.hours`; Nadelwert auf 0–3000 begrenzt.

### Tank-Darstellung (gemeinsam für MOTOR-Diesel, TANKS-Wasser, TANKS-Diesel)

- Gemeinsamer Code `build_tank()` / `update_tank()`; aufrechter, rechteckiger Tank, Rahmen 2 px, gedämpftes Grau (`COLOR_MUTED`), geringe Auffälligkeit in DAY und NIGHT.
- Füllstand proportional (0–100 % begrenzt), Oberfläche als stilisierte Welle (dekorativ, nicht animiert), Füllung bleibt im Tank.
- Prozentwert `XX %` im Flüssigkeitsbereich zentriert; darunter `XX l / 150 l`.
- Schwellen: ab 30 % normal, unter 30 % und ab 15 % Warnung (orange), unter 15 % kritisch (rot `0xC62828`, deckend). Nur die Flüssigkeit wird eingefärbt.
- Hierarchie: Normal → Orange → Rot.
- DAY: Wasser blau `0x3A7CA5`, Diesel amber `0xA8691A` (je 60 % Deckkraft); Warnung `0xF2A03D` deckend.
- NIGHT: Wasser `0x7A1E18`, Diesel `0x9C4A22` (je 60 %); Warnung gedämpftes Dunkelorange `0x8C5A0C` mit 70 % Deckkraft (akzeptiert); Kritisch rot wie DAY.

### TANKS-Screen

- WASSER links, DIESEL rechts, gleiche Größe (256×330 px), gleiche Abstände und Typografie, nur diese zwei Tanks.
- Gleiche Visualisierung, Schwellen, Prozentplatzierung, Literanzeige und Rahmenstil wie MOTOR-Tank.

### DAY / NIGHT

- DAY-Baseline und aktuelle NIGHT-Palette B bleiben geschützt; Tank-Warnverhalten in NIGHT akzeptiert.
- Helligkeit bleibt unabhängig von DAY/NIGHT.

### Synthetische Daten (nur UI-Bewertung)

- Bei `synthetic_data` laufen die Tanks mit einem deterministischen 60-s-Dreieckszyklus 35 % ↔ 10 % (`tank_test_level()`): MOTOR-Diesel und TANKS-Diesel gleich (Offset 17 s), TANKS-Wasser Offset 0 s. TESTDATEN-Kennzeichnung und orange Testwerte bleiben.

Nicht akzeptiert, weiterhin Platzhalter:

- reale Tankkapazitäten (150 l für Diesel und Wasser ist nur angenommen, aus Modell-Default und Testdaten abgeleitet)
- Sensorkalibrierung, Tankkalibrierkurven, Sendermapping
- reale Diesel- und Wassermengenberechnung
- finale NMEA-2000-Integration und endgültige Datenquellenzuordnung
- Finales Simulationsverhalten ist ebenfalls nicht akzeptiert; die synthetischen Tankdaten können später entfernt werden. Siehe ACCEPTED_FEATURES.md.

Akzeptierte Baseline: Layout, Visualisierung, Farblogik, Warnlogik, Tankverhalten, analoges Drehzahlkonzept. Spätere Kalibrierarbeit muss die akzeptierte UI erhalten, sofern nicht ausdrücklich freigegeben.

Schutzregeln:

- AppModel, SyntheticDataProvider und bestehende Datenquellen bleiben unverändert.
- DISPLAY-Architektur und Trennung Helligkeit/Darstellung bleiben unverändert.
## Geschützte Dateien

Während normaler UI-Iterationen nicht verändern:

- `src/rgb_lcd_port.cpp/.h`
- `src/lvgl_port.cpp/.h`
- `src/gt911.cpp/.h`
- `src/touch.cpp/.h`
- `src/i2c.cpp/.h`
- `src/io_extension.cpp/.h`
- `src/backlight.cpp/.h`, sofern die Aufgabe nicht ausdrücklich Backlight betrifft
- `src/sv_latin_fonts.c`, sofern die Aufgabe nicht ausdrücklich Fonts betrifft

## Zwingender Ablauf je Iteration

1. `git status` muss sauber sein.
2. Genau ein sichtbares Ziel festlegen.
3. Nur minimal notwendige Dateien ändern.
4. Build.
5. Upload und Hardwaretest.
6. Nutzer entscheidet: akzeptieren oder verwerfen.
7. Bei Akzeptanz sofort Commit.
8. Bei Fehlschlag zum letzten bestätigten Commit zurückkehren, nicht weitere Reparaturen auf den Fehler stapeln.

## Verboten

- Keine komplette neue `ui.cpp`, wenn ein kleiner Patch genügt.
- Keine mehreren UI-Funktionen in einer Iteration.
- Keine Änderung an funktionierenden Hardwaretreibern ohne nachgewiesenen Hardwarefehler.
- Kein Fontwechsel für die gesamte UI.
- Keine erfundenen Layouts, Datenquellen oder Alarmregeln.

## Hardware-akzeptierter GRAPHEN-Screen (Baseline, 2026-10-07)

Nutzerbestätigung: `ACCEPTED ON HARDWARE`. Nur UI in `src/ui.cpp` (`show_graphs()`, `graph_refresh()`, `graph_layout()`, `graph_place_labels()`); Änderungen nur nach ausdrücklicher Freigabe. Künftige History-Speicherung muss diese UI erhalten.

Tabs: BAROMETER, TWS, TWA (ein gemeinsames Chart-Widget, Verlauf bleibt beim Tabwechsel erhalten).

Allgemein:

- Responsive Breite: Das Diagramm füllt die Breite des Hauptbildschirms und wird bei eingeklapptem Burger-Menü breiter (zentraler `mainc`-Resize-Handler). Der gleiche Zeitraum wird nur höher aufgelöst; keine zusätzliche Historie wird sichtbar.
- Seitentitel GRAPHEN entfernt, Tabs oben, Diagramm nutzt die gewonnene Höhe.
- Achsenbeschriftungen akzeptiert (Y: `DRUCK [hPa]`, `TWS [kn]`, `TWA [°]`); MIN/MAX-Zeile entfernt; aktueller Wert mit Einheit bleibt.
- Jede horizontale Gitterlinie hat ein passendes Y-Label, jede vertikale Gitterlinie ein Zeitlabel.

Zeitauswahl:

- ZEIT ist der Bedienknopf für den Zeitraum; Auswahl 1 h, 3 h, 12 h, 24 h; Zeitlabels (`-60 min … JETZT` bzw. `-3 h … JETZT` usw.).
- UI-Konzept akzeptiert. Die Speicherung ist NICHT akzeptiert: die Auswahl ändert nur Skala und Labels, die vorhandene 10-Minuten-Vorschau füllt nur den rechten Teil.

Y-Skalen:

- BAROMETER: dynamisch aus dem angezeigten Zeitraum, Untergrenze abgerundet, Obergrenze aufgerundet, 5-hPa-Raster (größere Vielfache bei großen Spannen).
- TWS: Untergrenze fest 0 kn, Obergrenze dynamisch aufgerundet, 5-/10-kn-Raster (bei sehr großen Werten 20/50).
- TWA: fest 0–360° (0/90/180/270/360), Wrap-Behandlung: keine falsche Linie über die 0°/360°-Grenze.

Synthetische Graphdaten: nur zur UI-Bewertung akzeptiert, nicht final (u. a. synthetischer Luftdruck in `synthetic_data_provider.cpp`).

Ausdrücklich NICHT akzeptiert:

- displaylokale History-Speicherung, 36-h-Ringpuffer, Langzeit-Retention
- Sampling-Architektur (derzeit lokale Vorschau: 120 Punkte, 5 s, ca. 10 min, nur RAM)
- HALMET-History, RequestHistory-Protokoll
- Flash-/NVS-Persistenz
- finale NMEA-2000-Graphintegration, finales Graph-Datenmodell

## Kurzzeit-Wetterhistorie im RAM (2026-10-07)

### Auf Hardware akzeptiert
- GRAPHEN-UI und Zeitbereichsauswahl (1 h / 3 h / 12 h / 24 h)
- Ein-Minuten-Samplefortschritt
- Historie bleibt beim Wechsel von Tabs und Zeitbereichen erhalten
- Nicht verfügbare Historie bleibt leer (kein Auffüllen, keine Extrapolation)
- Responsive Diagrammbreite
- Anzeigeverhalten 1 h / 3 h / 12 h / 24 h

### Implementiert, vorläufig akzeptiert (noch nicht über die volle Dauer beobachtet)
- 36-Stunden-RAM-Ringpuffer, 2160 Ein-Minuten-Samples (`include/meteo_history.h`, `src/meteo_history.cpp`)
- Überschreiben des ältesten Samples bei vollem Puffer
- Bucket-Reduktion bei langen Zeiträumen (240 Renderpunkte)
- Gleichzeitiger Zugriff: Mutex, UI arbeitet nur auf Snapshot-Kopie
- Sample: 14 Byte (Druck 0,1 hPa, Temperatur 0,1 °C, Feuchte %, TWS/Böe 0,1 kn, TWA/TWD °, Validitätsmaske); 30.240 Byte Ring + 2.880 Byte Render-Workspace
- Sampling in `main.cpp` einmal pro Minute, unabhängig von Seite und Tab; `Model.meteo_valid` markiert gültige Werte
- Synthetische Werte laufen über denselben Sampling-Pfad (langsame Trends, TESTDATEN)

### Ausdrücklich NICHT implementiert / NICHT akzeptiert
- Historie über Reset oder Stromausfall hinweg
- Flash- oder NVS-Historie
- HALMET-Historienübertragung
- RequestHistory
- Finale NMEA-2000-Integration
- Finale meteorologische Auswertung (Tendenz, Prognose)

## Hardware-akzeptierte GRAPHEN-Baseline mit 4 Tabs (Checkpoint, 2026-10-07)

Ersetzt die frühere Beschreibung der drei Tabs; die Kurzzeit-Wetterhistorie (RAM) darüber bleibt gültig.

### Allgemein
- Tabs: BAROMETER, TWS, TWA, AUSSENTEMP. (gleiche Größe und Abstände)
- Gemeinsame 36-h-RAM-Wetterhistorie, ein Sample pro Minute, kein zweiter Puffer
- Zeiträume 1 h / 3 h / 12 h / 24 h über das gemeinsame ZEIT-Menü
- Responsive Breite (Burger-Menü), Tabwechsel und Zeitraumwechsel löschen die Historie nicht
- Zeile "LETZTE …" entfernt, aktueller Wert bleibt
- 240 Renderpunkte, Bucket-Reduktion bei langen Zeiträumen

### BAROMETER
- Dynamische Min/Max-Skalierung, gerundete Achsgrenzen (5-hPa-Raster), hPa-Gitterlabels

### TWS / BÖE
- TWS: blaue Linie (DAY); untere Grenze fest 0 kn; obere Grenze gerundet über den höchsten sichtbaren Wert von TWS und BÖE; durchgehende Linie
- BÖE: zweite, rote Linie, gleiche Achsen und gleicher Zeitraum; Bucket-Maximum bleibt erhalten, damit Spitzen sichtbar bleiben
- NIGHT ohne Blau: TWS gedämpftes Rot, BÖE kräftigeres Rot
- BÖE-Definition im Speicher: höchster gelieferter gültiger Upstream-Böenwert je Minute (Minutenakkumulator, `meteo_history_observe`), ungültig nur wenn in der Minute nichts geliefert wurde

### TWA
- Lokaler Windrichtungs-Trend: Winkel-Unwrapping nur für die Darstellung (kürzester Weg, Neustart nach Lücke), gespeicherte Werte bleiben 0–359°
- Dynamische Y-Achse (Schritte 5/10/20/30 … °, Mindestspanne 20°), Labels und Kopfwert normalisiert auf 000–359°

### AUSSENTEMP.
- Daten aus `MeteoField::Temperature` der bestehenden Historie
- Dynamische Skalierung, Schritte 1/2/5/10 °C, ganzzahlige Labels, negative Werte unterstützt

### Synthetische Daten (nur UI-Bewertung)
- Langsame Trends; BÖE simuliert: nahe TWS, deterministische Böenereignisse. Visual simulation only. This does not constitute a measured standards-based gust.

### Weiterhin NICHT implementiert / NICHT akzeptiert
- Echte BÖE: Upstream-Berechnung (HALMET: 3-s-Mittel aus wahrem Wind, ggf. DWD-Qualifikation mit 10-min-Mittel) und Protokollfelder für Böenwert/Validität
- Persistenz über Reset, Flash/NVS-Historie, HALMET-Historienübertragung, RequestHistory, finale NMEA-2000-Integration, finale meteorologische Auswertung

## Hardware-akzeptierte WETTER-Baseline (lokale Mustererkennung, Checkpoint 2026-10-07)

Status: auf Hardware akzeptiert. Geschuetzte Baseline. Aenderungen nur nach ausdruecklicher Freigabe.

### Layout (src/ui.cpp, show_weather / weather_refresh)

- Oberer Informationsbereich: Luftdruck (gross), Druckaenderung ueber 3 h, Aussentemperatur, Luftfeuchtigkeit; Platz fuer weitere Felder reserviert.
- Hauptpanel: eine grosse Hauptmeldung und bis zu drei numerische Belegzeilen.
- Fussbereich (zwei Zeilen, gedaempft): LOKALE MUSTERERKENNUNG / KEINE AMTLICHE WARNUNG ODER VORHERSAGE.
- DAY- und NIGHT-Darstellung akzeptiert (Farben ueber THEME_MAP, keine Helligkeitsaenderung).

### Regelwerk (geordnet, die erste passende Regel gewinnt)

Alle Auswertungen nutzen die vorhandene 36-h-RAM-Wetterhistorie (meteo_history_at / snapshot). Fehlende Eingaben ueberspringen die abhaengigen Regeln; es werden keine Werte erfunden.

0. NOCH NICHT GENUEGEND DATEN: kein 3-h-Druckwert (Beleg: Druckhistorie fuer 3 h noch nicht vollstaendig)
1. LOKALE STURMSIGNALE ERKENNBAR: dP3 <= -4,0 hPa und dTWS1h >= +5 kn und (dBOE1h >= +7 kn oder TWS >= 34 kn oder BOE >= 41 kn)
2. WINDFELD VERSTAERKT SICH: dTWS1h >= +4 kn und (TWS >= 22 kn oder BOE >= 28 kn oder dP3 <= -2,0 hPa)
3. UNRUHIGE LOKALE ENTWICKLUNG: mindestens 3 von 5 Signalen: dP3 <= -2,0 hPa; dFeuchte3h >= +10 %; (BOE - TWS) >= 8 kn; |Winddrehung 1 h| >= 25 Grad; dTWS1h >= +4 kn
4. LOKALES MUSTER PASSEND ZU EINER KALTFRONT: dP3 <= -2,0 hPa und (dTWS1h >= +3 kn oder Linksdrehung >= 20 Grad / 1 h) und dT3h >= -0,5 Grad C
5. LOKALES MUSTER PASSEND ZU EINEM FRONTDURCHGANG: 6-h-Druckminimum >= 2,0 hPa unter dem Druck von vor 6 h, Minimum mindestens 30 min alt, aktueller Druck >= 1,5 hPa ueber dem Minimum, und (dT3h <= -1,5 Grad C oder Rechtsdrehung >= 30 Grad / 3 h)
6. WARME UND FEUCHTERE LUFT ERKENNBAR: dFeuchte3h >= +10 %, dT3h >= +1,0 Grad C, dP3 < 0
7. STARKER DRUCKFALL: dP3 <= -4,0 hPa oder dP12 <= -8,0 hPa
8. DRUCKFALL ERKENNBAR: dP3 <= -1,0 hPa
9. STARKER DRUCKANSTIEG: dP3 >= +4,0 hPa
10. DRUCKANSTIEG UND RUHIGERE ENTWICKLUNG: dP3 >= +2,0 hPa, dTWS1h <= +2 kn, dFeuchte3h < +10 %
11. WINDSITUATION ENTSPANNT SICH: dTWS1h <= -4 kn und dBOE1h <= -5 kn
12. KEIN MARKANTES LOKALES WETTERSIGNAL: |dP3| < 1,0 hPa, |dTWS1h| < 4 kn, |dFeuchte3h| < 10 % (TWS- und Feuchtehistorie vorhanden)
13. LOKALE ENTWICKLUNG NICHT EINDEUTIG: Rueckfall, wenn keine Regel passt

- BOE bedeutet hier die kontinuierliche Boengeschwindigkeit aus der vorhandenen Historie (kein DWD-qualifiziertes Ereignis). Simulierte BOE bleibt TESTDATEN.
- Belegzeilen zeigen die tatsaechlich zutreffenden Aenderungen mit Wert und Zeitraum (z. B. Druck -4.3 hPa / 3 h, Wind +6.0 kn / 1 h, Boe +8.4 kn / 1 h, Feuchte +13 % / 3 h, Temperatur -2.0 C / 3 h, Winddrehung 34 Grad / 1 h). Die Zahlen sind aussagekraeftiger als die Ueberschrift.
- Farben: Sturmsignale/Warnmeldungen im Warnrot (themed COLOR_GUST), verbessernde Lagen gruen, neutral normal, keine Daten gedaempft.
- Temporaerer Demo-Modus (nur bei synthetic_data): zyklische Anzeige aller 14 Meldungen alle 20 s; beruehrt weder Ringpuffer noch Regelwerk. Reines UI-Testverhalten.

### Regionaler Geltungsbereich und Grenzen

- Bevorzugtes Einsatzgebiet: Nordsee und Ostsee.
- Die Schwellwerte sind vorlaeufige Bordheuristiken und nicht wissenschaftlich fuer Nord- oder Ostsee validiert.
- Erkannt werden nur lokale Messmuster. Lage von Fronten, Stuermen oder Drucksystemen wird nicht bestimmt.
- Keine amtliche Warnung und keine Vorhersage. Amtliche Seewetterberichte und Warnungen bleiben massgeblich.

### Weiterhin offen

- Auswertung gegen reale Nord- und Ostsee-Messungen
- Vergleich mit amtlichen DWD-Seewetterberichten und -Warnungen
- Schwellwert-Tuning anhand aufgezeichneter Toerns
- finale NMEA-2000-Datenquellen und HALMET-Integration
- persistente Historie ueber Reset/Spannungsverlust
- raeumliche Wetterdaten; Niederschlag, Bewoelkung, Sicht, Radar, Blitzdaten
- Integration amtlicher Warnungen

### Schutzregel

Zukuenftige Wetterarbeit muss Seitenlayout, Informationshierarchie, vorsichtige lokale Musterwortwahl, numerische Belegzeilen und DAY/NIGHT-Verhalten erhalten, sofern nicht ausdruecklich anders freigegeben.
## Architekturgrenze HALMET / DISPLAY (freigegeben 2026-10-07)

Status: freigegebene Architekturentscheidung. Keine Implementierung, keine Protokolländerung, keine UI-Änderung.

### Eigenständiges HALMET-Schwesterprojekt (bestätigt 2026-10-18)

- HALMET-Firmwareprojekt: `C:\Projekte\SV_MALE\HALMET`; DISPLAY bleibt eigenständig in `C:\Projekte\SV_MALE\DISPLAY`. Getrennte Quellcodes und Git-Historien.
- HALMET basiert direkt auf dem offiziellen Hat-Labs-Upstream `hatlabs/HALMET-example-firmware`, Branch `main`, Basis-Commit `20d2a944cf4df9d7ca3ad97036b644037d31db67`.
- HALMET führt eigenes Projektgedächtnis: `AI_WORKING_STATE.md` sowie `docs/project/ARCHITECTURE.md`, `CURRENT_STATE.md`, `DECISIONS.md` und `DISPLAY_INTERFACE.md`.
- HALMET ist autoritativ für Sensorerfassung, NMEA-2000-Empfang, Rohwerte, Kalibrierung, Linearisierung, sensorische Filterung, Plausibilitätsprüfung, Einheitenumrechnung, Datenvalidität, Datenalter/Zeitstempel, persistente Kalibrierdaten und normalisierte Datenbereitstellung.
- DISPLAY bleibt HMI und Interpretation: Darstellung, Benutzerinteraktion, Graphen, 36-h-Historie, Trends, Wetterinterpretation/-hinweise, Sonnenberechnung, Mondphase, Kalibrierassistenten sowie visuelle Animation und rein optische Dämpfung. Keine eigene Messwertfilterung zur Reparatur schlechter Sensorik.
- Gemeinsamer Pfad: `SIMULATION: SyntheticDataProvider → AppModel`; `REALDATA: HALMET → AppModel`; danach identisch `AppModel → Model → UI / Historie / Berechnungen`. Der Anschluss darf keine Neuerstellung der DISPLAY-Fachlogik erfordern.
- Fehlende Realdaten bleiben ungültig/nicht verfügbar; ein Zahlenwert allein behauptet keine Gültigkeit. Fehlende Tank-, RPM-, Druck- oder Wellenwerte sind weder gültige Nullwerte noch plausible Ersatzwerte.
- Rückweg `DISPLAY → HALMET`: Alarmquittierung, Kalibrierbefehle und Kalibrierwerte; weitere Steuerbefehle nur nach ausdrücklicher Definition. Kalibrierung: DISPLAY fordert an → HALMET erfasst Rohwert, berechnet, prüft und speichert persistent → HALMET bestätigt → DISPLAY aktualisiert Anzeige/Status.
- Lokale DISPLAY-Kalibrierlösungen bleiben unverändert als Übergangszustand bestehen; nicht als dauerhafte konkurrierende Kalibrierung weiterentwickeln.
- HALMET liefert für Seegang insbesondere `significant_wave_height_m`, `wave_period_s`, `roll_degrees` mit Validität und Datenalter. Signifikante Wellenhöhe wird auf HALMET berechnet, im DISPLAY nicht aus Heave rekonstruiert; keine Kenntnis von PGNs oder physischen Sensorquellen im DISPLAY erforderlich.
- Transportnachtrag 2026-10-25: Modbus RTU ueber RS-485 ist festgelegt; ausschliesslich der [gemeinsame Schnittstellenvertrag](../HALMET/SV_MALE_HALMET/docs/project/DISPLAY_INTERFACE.md) fuehrt die Definitionen. Register und Messdatenmapping bleiben dort DRAFT/offen; keine eigenen Frames oder spekulativen Pinfreigaben.
- Gemeinsam abgestimmt werden nur Verantwortungsgrenze, benötigte Daten, Datenrichtung, Validität/Status, Kalibrierabläufe und später das Protokoll. Keine automatische Synchronisation und keine Übernahme projektspezifischer Implementierungsdetails.
- Diese Präzisierung ist maßgeblich gegenüber älteren, engeren HMI-Beschreibungen; sie dokumentiert keine neue Firmwareimplementierung oder Hardwareabnahme.

### Präzisierung der HALMET/DISPLAY-Trennung

- HALMET ist das zentrale Sensor- und NMEA-2000-Gateway.
- NMEA-2000-Daten werden von HALMET empfangen und über die HALMET↔DISPLAY-Verbindung an das DISPLAY weitergegeben.
- Das DISPLAY besitzt keine eigene NMEA-2000-Verarbeitung.
- Sensorische Kalibrierung, Linearisierung, Plausibilisierung und Filterung/Glättung erfolgen auf HALMET.
- Dies gilt sowohl für direkt an HALMET angeschlossene Sensoren wie Tanks/RPM als auch für Messwerte aus NMEA 2000 wie Wind.
- Das DISPLAY erhält aufbereitete Messwerte und übernimmt Darstellung, UI, Graphen, 36-h-Historie, Trends und Wetterinterpretation.
- Keine zusätzliche Messwertfilterung im DISPLAY. Rein optische Anzeigeanimationen bleiben davon unberührt.

### HALMET besitzt (Sensor-Domäne, Single Source of Truth)

- Sensorerfassung, Kalibrierung, Linearisierung, Filterung, Plausibilitätsprüfung
- Umrechnung in physikalische Einheiten
- persistente Kalibrierdaten
- Beispiele: Kraftstofftank-, Frischwassertank-, Fäkalientank-Kalibrierung, Drehzahl-Kalibrierung, künftige Sensoren
- HALMET ist alleiniger Eigentümer aller Kalibrierdaten.
- Ueber die DISPLAY-Schnittstelle gehen nur normalisierte Daten, die angezeigt, gespeichert oder fuer Berechnungen benoetigt werden; keine rohen N2K-Telegramme. Keine Wetterdiagnosen, Wetterinterpretationen, Trendmeldungen, Frontmuster oder UI-spezifischen Bewertungen von HALMET.

### DISPLAY besitzt (Darstellung und Interpretation)

- UI, Graphen, 36-h-Historie, Trendberechnung
- Wetterinterpretation, Wettermustererkennung, Benutzermeldungen
- Kalibrierdialoge und Kalibrierstatus-Anzeige
- DISPLAY besitzt niemals Kalibrierwerte oder Koeffizienten.

### Wetter

- Wetter bleibt DISPLAY-Funktion.
- HALMET liefert nur kalibrierte Livewerte: Luftdruck, Temperatur, Luftfeuchte, TWS, Böe, TWD/TWA, künftige meteorologische Sensoren.
- DISPLAY besitzt Historie, Graphen, Trenderkennung, Wetterregeln, Mustererkennung und Wettermeldungen (z. B. LOKALE STURMSIGNALE ERKENNBAR, LOKALES MUSTER PASSEND ZU EINER KALTFRONT, DRUCKFALL ERKENNBAR, KEIN MARKANTES LOKALES WETTERSIGNAL). Diese dürfen nicht nach HALMET wandern.
- Das bestehende Wetterverhalten entspricht bereits dieser Architektur.

### Kalibrier-Interaktionsmodell (künftig)

DISPLAY fordert Aktion an -> HALMET führt Kalibrierung durch -> HALMET speichert -> HALMET bestätigt -> DISPLAY lädt Kalibriermetadaten und Status neu. DISPLAY hält nie eine maßgebliche Kopie.

Logische Protokollkonzepte (nur Konzept, keine Payloads): Capability-Abfrage, Kalibrierstatus-Abfrage, Kalibriermetadaten, Kalibrierung starten/abbrechen, Live-Rohwerte, Kalibrierpunkt übermitteln, speichern, verwerfen, Rücksetzen auf Standard, Ergebnis- und Fehlermeldung.

### Bekannte architektonische Schuld

- Feste Tankkapazität im DISPLAY (TANK_CAPACITY_L in src/ui.cpp) ist vorläufig.
- Tankkapazität und Litermengen sollen künftig von HALMET stammen; DISPLAY soll kalibrierte Tankdaten und Metadaten von HALMET verwenden.
- Der RPM-Skalenendwert im UI ist reine Darstellung und derzeit unkritisch.

### Schutzregel

Sensorverarbeitung -> HALMET. Interpretation und Darstellung -> DISPLAY. Abweichungen nur nach ausdrücklicher Freigabe.
## Drehzahlkalibrierung (SETUP -> SCHIFF -> DREHZAHL) - hardwaregetestet und vom Nutzer akzeptiert

Status: akzeptiert. Temporäre Ausnahme von der HALMET-Besitzregel (siehe oben): Faktor vorläufig lokal im DISPLAY.

### Bedienablauf

- Zwei normale Eingabekacheln: FAKTOR und REFERENZDREHZAHL. Keine Radio-Buttons, keine "(X)"/"( )"-Anzeige, keine Modusumschaltung.
- FAKTOR: öffnet modalen Zahlendialog mit Touch-Tastatur (Dezimalzahl, vorausgefüllt). Der eingegebene Faktor wird als Kalibrierwert verwendet.
- REFERENZDREHZAHL: öffnet denselben Dialog (nur Ganzzahl, vorausgefüllt). Faktor = Referenzdrehzahl / Rohdrehzahl; dieser berechnete Faktor wird verwendet.
- Immer genau ein Kalibrierweg aktiv: die zuletzt angetippte/bestätigte Eingabe gewinnt. Bei FAKTOR wird der Referenzwert ignoriert, bei REFERENZDREHZAHL der direkte Faktorwert.
- ÜBERNEHMEN speichert den resultierenden Faktor; ZURÜCK verlässt die Seite. Die Seite zeigt Rohdrehzahl, angezeigte Drehzahl, Faktor und den neuen Faktor.
- Nur Bedingung: Faktor > 0. Keine künstliche Ober- oder Untergrenze (Sensorkonzepte wie Lichtmaschine/W-Klemme mit unterschiedlicher Polpaarzahl und Übersetzung).
- Der Faktor wirkt sofort auf alle RPM-Darstellungen (Anwendung in ui_set_model auf m.rpm).

### Persistenz

- Gespeichert wird ausschließlich der resultierende Faktor: NVS-Namespace "rpmcal", Key "factor", Default 1.000.
- Vorläufig lokal im DISPLAY-NVS. Spätere Zuständigkeit: HALMET (Kalibrierung und Speicherung).

### Touch-Tastatur

- LVGL-Keyboard (Modus NUMBER) in einem Dialog-Panel auf settingsBody, Implementierung in rpm_dlg_open() in src/ui.cpp.
- Positionierungsfehler behoben: lv_keyboard_create richtet das Objekt mit LV_ALIGN_BOTTOM_MID aus, lv_obj_set_pos wirkte deshalb relativ zum unteren Rand und schnitt zwei Reihen ab. Korrekt: lv_obj_align(kb, LV_ALIGN_TOP_LEFT, 16, 118) bei Größe 776x222.
- Hardwaretest durch den Nutzer: Tastatur vollständig sichtbar und bedienbar, akzeptiert.

### Bekannte Einschränkung

- Es gibt kein RPM-Validitätsflag im Model; ungültige RPM erreicht die UI als 0.

## Historische Backlight-/Alarm-Teststände vom 2026-10-25

Die folgenden Abschnitte bis einschließlich „Freeze Alarm-Quittierungsanforderung“ dokumentieren den damaligen Teststand. Aussagen zu 30 s / 30000 ms, vollständigem AUTO-AUS über IO2=0 und unterdrücktem Wake-Touch sind seit 2026-11-07 überholt: aktuell gilt 180000 ms bis zur 10-%-Dimmung bei eingeschaltetem Display, danach normaler Touch mit Rückkehr zur Benutzerhelligkeit. Die bestätigte Alarmanzeige und Alarm-Wake-Sequenz bleiben erhalten; die neue Helligkeitsrückkehr beim Alarmende steht im aktuellen Meilenstein unten.

## Backlight AUTO / Touch-Wake - hardwarebestaetigt 2026-10-25 (historisch)

- Nutzer bestaetigt: AUTO schaltet nach 30 s vollstaendig AUS; Touch-Wake funktioniert 5/5; der Wake-Touch loest keine UI-Funktion aus.
- AUS schreibt nur IO2=0; Wake schreibt nur IO2=1, ohne PWM-Schreibzugriff.
- 30000 ms bleiben temporaerer Testtimeout; Backlight-Diagnosen und START/reset_reason bleiben erhalten.
- Synthetischer Alarmtest bleibt deaktiviert. Andere offene Alarm-/Daten-/UI-Aenderungen sind nicht Bestandteil dieses Backlight-Commits.
- Git-Ausgangspunkt: `1de626b`; diese Hardwarebestaetigung ersetzt aeltere Aussagen zum nicht funktionierenden AUTO/Wake.

## Freeze des wiederhergestellten Projektstands 2026-10-25

- Aktueller Hardwarezustand vom Nutzer akzeptiert: N2K/Status wieder korrekt, Touch-Wake aktuell wieder vernuenftig.
- AUTO-Backlight bleibt im 30-s-Testmodus; vorhandene Diagnoseausgaben bleiben erhalten.
- Synthetischer Alarmtest deaktiviert; Alarmarbeiten hinten angestellt, Alarmarchitektur bleibt erhalten.
- Saemtliche wiederhergestellte Architektur-/HMI-Arbeit bleibt geschuetzt und vollstaendig erhalten.
- Vollstaendige Sicherungsbasis: `dc7ea6a`; dieser Freeze sichert zusaetzlich den deaktivierten Alarmtest und diese Statusnotiz. Keine Funktionsaenderung.
- Dieser Abschnitt sichert den historischen Stand vom 2026-10-25. Für das aktuelle Seegangs-/Backlight-Verhalten ist der Meilenstein 2026-11-07 maßgeblich.

## Freeze Alarm-Wake - hardwarebestaetigt 2026-10-25

- Nutzer bestaetigt: AUTO schaltet vollstaendig AUS, Touch-Wake funktioniert und FIRE weckt das ausgeschaltete Display zuverlaessig.
- Funktionierender Alarmbeginn bei AUS: ausschliesslich IO2=1, danach on=true; in genau diesem Uebergang kein hw(100). Maximale Alarmhelligkeit nach Wake ist damit noch nicht umgesetzt.
- 30-s-Testtimeout sowie bestehende Backlight-/START- und FIRE-ON/OFF-Diagnosen bleiben erhalten.
- Aktueller einmaliger FIRE-Test pro Neustart: 0-35 s alarmfrei, 35-45 s FIRE unquittiert, ab 45 s alarmfrei; keine zweite Alarmart.
- Dieser bestaetigte Stand ersetzt den vorherigen Freeze hinsichtlich Alarmtest und Alarm-Wake; gesamte Architektur-/HMI-Arbeit bleibt erhalten. Ausgangsanker: `57f6409`.

## Freeze Alarm-Wake mit maximaler Helligkeit - hardwarebestaetigt 2026-10-25

- Nutzer bestaetigt: AUTO nach 30 s vollstaendig AUS, Touch-Wake und FIRE-Wake aus AUS funktionieren zuverlaessig; maximale Alarmhelligkeit funktioniert ebenfalls.
- Alarm-Wake bleibt IO2=1 -> on=true, ohne hw(100) im Wake-Uebergang. Maximale Helligkeit folgt einmalig im folgenden backlight_tick() per PWM=0 ohne erneuten IO2-Zugriff.
- Nach Alarmende funktionieren AUTO-Off und Touch-Wake weiter.
- 30-s-Testtimeout, bestehende Diagnosen und einmaliger FIRE-Test von 35-45 s bleiben vorerst erhalten.
- Ausgangsanker: `0007fa1`; dieser Hardwarebefund ersetzt die vorherige Aussage, dass maximale Alarmhelligkeit nach Wake noch nicht umgesetzt sei. Sonstige Architektur-/HMI-Arbeit bleibt erhalten.

## Freeze Mehrfachalarm-Anzeige - hardwarebestaetigt 2026-10-25

- Nutzer bestaetigt: Touch-Wake funktioniert, FIRE weckt aus AUS, maximale Alarmhelligkeit funktioniert und AUTO funktioniert nach Alarmende weiter.
- FIRE und BILGE funktionieren gleichzeitig; bei dieser Kombination zeigt das Overlay den Zusatzalarm als "+ BILGE".
- Einmaliger synthetischer Test pro Neustart: 0-35 s alarmfrei, 35-40 s FIRE, 40-45 s FIRE+BILGE, ab 45 s alarmfrei; beide unquittiert.
- 30-s-Testtimeout, bestehende Diagnosen und bestaetigte Wake-Sequenzen bleiben erhalten. Keine Quittierung, Historie oder HALMET-Protokollerweiterung.
- Ausgangsanker: `a0deef5`; dieser Hardwarebefund ersetzt den vorherigen reinen FIRE-Teststand. Sonstige Architektur-/HMI-Arbeit bleibt erhalten.

## Freeze Alarm-Quittierungsanforderung - hardwarebestaetigt 2026-10-25

- Nutzer bestaetigt: Touch-Wake, Alarm-Wake, maximale Alarmhelligkeit, FIRE+BILGE und Zusatzalarmname funktionieren.
- HORN QUITTIEREN erzeugt pro Tastendruck: `ALARM ACK BUTTON`, `ALARM ACK REQUEST mask=0x...`, `ALARM ACK TRANSPORT unavailable`.
- `ack()` uebergibt die aktive Maske an `request_alarm_acknowledgement()` in der Datenquellengrenze (`include/data_source.h`, `src/data_source.cpp`); Ergebnis aktuell ausdruecklich `TransportUnavailable`.
- Keine lokale Fake-Quittierung, Maskenaenderung, Overlay-Schliessung oder erfundene HALMET-Bestaetigung. Kein Transport/Protokoll implementiert; kein behauptetes submitted.
- Ausgangsanker: `f7f8999`; bestaetigte Wake-/Backlight-Funktionen, 30-s-Testtimeout, Alarmtest und Diagnosen bleiben erhalten.

## Gemeinsamer Modbus-Schnittstellenvertrag HALMET <-> DISPLAY (2026-10-25)

- Einzige fuehrende Source of Truth: [HALMET DISPLAY_INTERFACE.md](../HALMET/SV_MALE_HALMET/docs/project/DISPLAY_INTERFACE.md). Keine zweite Registertabelle im DISPLAY.
- Modbus RTU ueber 2-Draht-RS-485; DISPLAY = Master/Client, HALMET = Slave/Server, Adresse 1; 19200 Baud, 8 Datenbits, gerade Paritaet, 1 Stoppbit (8E1).
- Keine Broadcast-Befehle, keine eigene Frame-, CRC- oder ACK-Struktur; Modbus-Standardfunktionen und eine gepflegte Modbus-Bibliothek verwenden.
- Bestaetigt: integrierter Waveshare-7B-RS-485-Port, GPIO16 = TX, GPIO15 = RX, hardwareseitig automatische Richtungsumschaltung, schaltbare 120-Ohm-Terminierung.
- HALMET benoetigt einen externen 3,3-V-RS-485-Transceiver. TX GPIO17, RX GPIO16 und DE/RE GPIO32 sind ausschliesslich Implementierungsentwurf, nicht gegen die vollstaendige Boardbelegung oder auf Hardware freigegeben.
- Die fruehere direkte TTL-UART-Verbindung mit DISPLAY GPIO43/GPIO44 und 115200/8N1 ist ausdruecklich ueberholt; RS-485 ist kein blosser Fallback mehr.
- NMEA 2000 bleibt am HALMET. DISPLAY erhaelt nur normalisierte Daten fuer Anzeige, Speicherung oder Berechnungen, keine rohen N2K-Telegramme.
- HALMET bleibt Single Source of Truth fuer Sensorik, Validitaet, Kalibrierung und Alarmzustaende. Ohne echtes HALMET-Alarmbackend darf ALARM_ACK nur REJECTED liefern, keinen simulierten Erfolg.
- Registermap: STATUS: DRAFT – NICHT IMPLEMENTIERUNGSVERBINDLICH. Offene Definitionen und Hardwarefreigaben stehen ausschliesslich im fuehrenden Vertrag.
- Nur Dokumentationskonsolidierung: keine Firmwareaenderung, kein Build/Test und keine neue Hardwareabnahme. Bestaetigte UI-, Alarm- und Backlight-Baselines bleiben unveraendert.

## Hardware-akzeptierter Seegangs- und Backlight-Meilenstein (2026-11-07)

Status: `HARDWARE_ACCEPTED`. Nutzer bestätigt den aktuellen DISPLAY-Stand nach erfolgreichem Hardwaretest. Dieser Abschnitt hat für Seegang, Roll und Backlight Vorrang vor widersprechenden älteren Testständen.

### Seegang / Umgebung / Roll

- Bestehende Umgebung-Seite weiterverwendet: getrennte Kacheln WELLENHÖHE (letzte vollständige gültige Einzelwelle), HS (signifikante Wellenhöhe) und PERIODE (repräsentative Wellenperiode).
- Trenddarstellung: zunehmend / stabil / abnehmend; UNKNOWN erscheint als „Trend nicht verfügbar“. DISPLAY berechnet keinen Seegangstrend.
- Statusdarstellung hardwarebestätigt: „Noch nicht genügend Daten“, „Seegang wird neu aufgebaut“, „Seegangsdaten veraltet“ und „Seegangsdaten ungültig“; VALID zeigt die normale Darstellung.
- Nicht gültige Einzelwerte erscheinen als Striche mit Qualitätsangabe. Bei NOT_ENOUGH_DATA / REBUILDING darf die Einzelwellenhöhe bereits gültig sein, während Hs und Periode fehlen. Roll bleibt unabhängig.
- WELLE-Graph verwendet weiterhin Hs und dieselbe bestehende 36-h-RAM-Historie; keine zweite Historie.
- Bestehende Bootsgrafik und Wasserlinie erhalten. Rein visuelle 160-ms-Animation führt auch größere Winkeländerungen weich nach; keine sensorische Filterung im DISPLAY.
- Betrachtung in Fahrtrichtung mit Blick auf das Heck: Steuerbord liegt rechts im Bild. Positiver HALMET-Roll bedeutet weiterhin Steuerbordseite abgesenkt; nur die Zeichenrotation ist an diese Ansicht angepasst.
- Ungültiger Roll stoppt die Animation und blendet das Boot aus. Heave wird nicht angezeigt.
- Modellfelder für Einzelwellenhöhe, Hs, Periode, Trend, Status, jeweilige Qualität und getrennte Seegangs-/Roll-Datenalter vorhanden. HALMET-Codes werden explizit semantisch zugeordnet; unbekannte Codes werden nicht als gültig ausgelegt.
- Hardwarebestätigung gilt für Darstellung und Verhalten mit TESTDATEN: bestehender SyntheticDataProvider, deterministischer 300-s-Zustandszyklus, über DATA_SOURCE abschaltbar. Kein Modbus-Empfang, keine neue Registermap und keine bestätigte reale Sensor-/HALMET-Datenübertragung.
- Wetter-, Sonne-/Mondfunktionen, Farbpaletten, Navigation und Alarmanzeige bleiben unverändert.

### Backlight

- Benutzerhelligkeit aus der bestehenden Einstellung ist maßgeblich: 10–100 %. Keine separate AUTO- oder Alarm-Benutzerhelligkeit; der zuletzt eingestellte Wert wird im Backlight-Code im RAM gemerkt.
- IMMER AN bleibt dauerhaft eingeschaltet auf der vom Benutzer eingestellten Helligkeit.
- AUTOMATISCH AUS dimmt nach 3 Minuten ohne Touch (`180000 ms`) auf 10 %. Das Display bleibt eingeschaltet; kein vollständiges AUTO-Ausschalten über IO2.
- Touch stellt die eingestellte Benutzerhelligkeit beim nächsten Backlight-Tick unmittelbar wieder her und wird normal als UI-Eingabe verarbeitet, nicht als reiner Wake-Touch unterdrückt. Die 3-Minuten-Inaktivitätszeit beginnt erneut.
- Alarm erzwingt weiterhin temporär 100 %. Beim Übergang Alarm aktiv -> beendet stellt `backlight_alarm()` die Benutzerhelligkeit wieder her (z. B. 50 % -> 100 % -> 50 %).
- Alarmhelligkeit überschreibt den gemerkten Benutzerwert nicht. Bestehende Alarm-Wake-/Anzeige- und Alarmbeginn-Logik bleiben erhalten.
- Active-low-PWM-Richtung unverändert: `pwm = 97 - (percent * 97 / 100)`; 100 % entspricht PWM 0, 10 % entspricht PWM 88.
- TAG / NACHT / AUTO unter DARSTELLUNG bleiben von der Benutzerhelligkeit getrennt. Benutzerhelligkeit weiterhin ohne NVS-Persistenz, nach Reset 100 %.
- Der frühere 30-s-Testtimeout, vollständiges AUTO-AUS und die Wake-Touch-Unterdrückung sind keine aktuelle Backlight-Baseline mehr.

### Sicherung / Grenzen

- Letzter DISPLAY-Build `waveshare_7b`: SUCCESS; anschließend vom Nutzer auf Hardware bestätigt, einschließlich Helligkeitsrückkehr nach Alarmende.
- Meilenstein umfasst `include/app_types.h`, `src/main.cpp`, `src/synthetic_data_provider.cpp`, `src/ui.cpp`, `src/backlight.cpp` und dieses Projektgedächtnis.
- Hardwaretreiber, Modbus-/RS485-Implementierung, HALMET-Projekt und `.vscode/settings.json` sind nicht Bestandteil der Iterationen oder des Meilenstein-Commits.
- Commit-Nachricht: `feat: finalize sea state UI and backlight behavior`. Kein Push Bestandteil dieser Sicherung.
