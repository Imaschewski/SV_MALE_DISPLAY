# AI_WORKING_STATE.md

## Verbindlicher Arbeitsanker

Vor jeder weiteren Änderung vollständig lesen. Keine neue Architektur oder Komplett-Neuerzeugung ohne ausdrückliche Freigabe.

## Aktueller bestätigter Stand

- Projekt: Waveshare ESP32-S3-Touch-LCD-7B, 1024 × 600, LVGL 9.2.2.
- Display, Touch, Upload, USB-UART und LVGL funktionieren auf echter Hardware.
- PlatformIO-Umgebung: `waveshare_7b`.
- Flashen über USB TO UART, Schalter UART1.
- Backlight-PWM ist active-low: PWM 0 bedeutet maximale Helligkeit.
- Hauptnavigation und Untermenü-Grundgerüst funktionieren.
- Kacheln und Fenster sind scharfkantig.
- Burger-Menü befindet sich links oben.
- Das Burger-Menü kann ein- und ausgeblendet werden; die Hauptfläche nutzt den freien Bereich links.
- Die rechte HOME-Instrumentenleiste funktioniert als nach rechts ausfahrbare Schublade und wurde auf Hardware getestet und akzeptiert.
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

## Aktueller Git-Anker

- Commit: `7d1702e`
- Nachricht: `Update HOME layout and N2K coordinate display`
- Dieser Commit ist hardware-accepted und die verbindliche Projektbasis.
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
