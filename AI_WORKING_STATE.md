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
- GPS, N2K und HALMET sind in der Statusleiste sichtbar; offline wird grau dargestellt.
- Latin-Sonderzeichen funktionieren jetzt sichtbar auf Hardware: insbesondere `é`, `ä`, `ü`.
- ASCII bleibt im bisherigen LVGL-Montserrat-Stil.
- Zusätzliche Sonderzeichen kommen über `src/sv_latin_fonts.c`.

## Aktueller Git-Anker

- Commit: `b20b21b`
- Nachricht: `Add Latin-1 font support`
- Dieser Commit ist die verbindliche Ausgangsbasis für die nächste Änderung.

## Relevante frühere Git-Anker

- `21aeb0f` – UI navigation and submenu framework
- `b20b21b` – Add Latin-1 font support

## Verbindliche nächste Iteration

Nur Punkt 2 umsetzen:

- Beim Ausblenden des Burger-Menüs muss der freie linke Bereich dem Hauptfenster zugeschlagen werden.
- Beim Einblenden des Burger-Menüs muss das Hauptfenster wieder rechts neben der 144-px-Navigation beginnen.
- Keine Änderung an rechter Instrumentenschublade, HOME-Inhalten, GPS-Darstellung, Fonts, Hardwaretreibern oder Untermenüs in derselben Iteration.

## Noch offene spätere Aufgaben

1. Rechte HOME-Kacheln als Schublade nach rechts ein- und ausfahren.
2. HOME-Kopfzeile: `SV Malé   DJ 5057`.
3. Darunter GPS-Koordinaten maximal groß; bei fehlenden Daten Striche.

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
