# ACCEPTED_FEATURES

Hardware-akzeptierte, geschützte Funktionen. Änderungen nur nach ausdrücklicher Freigabe.
Details: siehe AI_WORKING_STATE.md.

## MOTOR

- Großes analoges Drehzahl-Rundinstrument akzeptiert (ca. zwei Drittel des Screens, kreisförmige Erscheinung).
- Nadel, Skala (0–3000 U/min, 270°), Beschriftungspositionen und digitaler RPM-Wert akzeptiert.

## MOTOR-Dieseltank

- Rechteckiger Tank, reduzierte Rahmenintensität.
- Wellenoberfläche, Prozentwert in der Flüssigkeit, Literanzeige.
- Farbhierarchie Normal (ab 30 %) → Warnung orange (ab 15 %) → kritisch rot (unter 15 %).
- NIGHT-Warnungsanpassung (gedämpftes Dunkelorange).

## TANKS-Screen

- WASSER links, DIESEL rechts.
- Gemeinsame Tankdarstellung, gemeinsames Warnverhalten, gemeinsames DAY/NIGHT-Verhalten.

## DAY / NIGHT

- Aktuelle DAY-Baseline und aktuelle NIGHT-Baseline sind geschützt.
- Helligkeit ist vollständig unabhängig von DAY/NIGHT.

## Synthetische Tankdaten

- Nur für die UI-Bewertung akzeptiert; das Verhalten kann später entfernt werden.

## Ausdrücklich NICHT final (Platzhalter)

- Tankkapazitäten (150 l ist nur angenommen)
- Sender- und Sensorkalibrierung, Tankkalibrierkurven
- reale Diesel- und Wassermengenberechnung
- finale NMEA-2000-Integration, finale Quellenzuordnung
- finales Simulationsverhalten

Künftige Arbeiten in diesen Bereichen müssen die akzeptierte UI erhalten, sofern nicht ausdrücklich freigegeben.

## GRAPHEN

- Tabs BAROMETER, TWS, TWA akzeptiert.
- Responsive Breite akzeptiert (breiter bei eingeklapptem Burger-Menü, gleicher Zeitraum, keine zusätzliche Historie).
- Seitentitel entfernt, Diagramm nutzt die Höhe; Achsenbeschriftungen akzeptiert; MIN/MAX-Zeile entfernt; aktueller Wert bleibt.
- ZEIT als Zeitraumsteuerung (1 h, 3 h, 12 h, 24 h): UI-Konzept akzeptiert, Speicherung noch nicht.
- BAROMETER: dynamische Y-Achse, 5-hPa-Raster, jede Gitterlinie beschriftet.
- TWS: Untergrenze fest 0 kn, dynamische Obergrenze, 5-/10-kn-Raster, jede Gitterlinie beschriftet.
- TWA: fest 0–360°, Wrap-Behandlung ohne falsche Linie.
- Synthetische Graphdaten nur für die UI-Bewertung, nicht final.
- Nicht akzeptiert: lokale History-Speicherung, 36-h-Ringpuffer, Retention, Sampling-Architektur, HALMET-History, RequestHistory, Flash-/NVS-Persistenz, finale NMEA-2000-Integration, finales Datenmodell.

Künftige History-Speicherung muss die akzeptierte GRAPHEN-UI erhalten, sofern nicht ausdrücklich freigegeben.

## Kurzzeit-Wetterhistorie (RAM)

Auf Hardware akzeptiert: GRAPHEN-UI und Zeitbereichsauswahl, Ein-Minuten-Samplefortschritt, Historie bleibt beim Wechsel von Tabs und Zeiträumen, leere nicht verfügbare Historie, responsive Breite, Anzeige 1 h / 3 h / 12 h / 24 h.

Implementiert, vorläufig akzeptiert (nicht über die volle Dauer beobachtet): 36-h-RAM-Ringpuffer mit 2160 Ein-Minuten-Samples, Überschreiben des ältesten Samples, Bucket-Reduktion bei langen Zeiträumen, gleichzeitiger Zugriff (Mutex + Snapshot).

Nicht implementiert / nicht akzeptiert: Persistenz über Reset/Stromausfall, Flash/NVS-Historie, HALMET-Historienübertragung, RequestHistory, finale NMEA-2000-Integration, finale meteorologische Auswertung.

## GRAPHEN-Baseline (4 Tabs, Checkpoint 2026-10-07)

Hardware akzeptiert: Tabs BAROMETER / TWS / TWA / AUSSENTEMP.; gemeinsame 36-h-RAM-Historie (1 Sample/min); Zeiträume 1/3/12/24 h; responsive Breite; gemeinsamer ZEIT-Selector; "LETZTE …" entfernt, aktueller Wert bleibt.
- BAROMETER: dynamisch, gerundet, hPa-Gitterlabels.
- TWS: blaue Linie, untere Grenze 0 kn, gerundete obere Grenze, durchgehend; BÖE als zweite rote Linie (NIGHT: gedämpftes bzw. kräftigeres Rot), Bucket-Maxima bleiben erhalten.
- TWA: Winkel-Unwrapping nur zur Darstellung, dynamische Y-Achse, normalisierte Labels (000–359°).
- AUSSENTEMP.: dynamische Skala (1/2/5/10 °C), negative Werte, Daten aus der bestehenden Historie.
- Synthetische BÖE ist reine Visualisierung, keine gemessene Böe.
Nicht akzeptiert: echte (DWD-kompatible) BÖE-Berechnung upstream, Protokollfelder, Persistenz, HALMET-Historie, finale N2K-Integration, Wetterauswertung.

## WETTER-Baseline: lokale Mustererkennung (Checkpoint 2026-10-07)

Auf Hardware akzeptiert (DAY und NIGHT):

- Oberer Bereich: Luftdruck, Druckaenderung 3 h, Aussentemperatur, Luftfeuchtigkeit; Platz fuer weitere Felder reserviert.
- Hauptpanel: grosse Hauptmeldung plus bis zu drei numerische Belegzeilen mit Wert und Zeitraum.
- Fuss: LOKALE MUSTERERKENNUNG / KEINE AMTLICHE WARNUNG ODER VORHERSAGE.
- Meldungen in fester Prioritaet, erste passende Regel gewinnt: LOKALE STURMSIGNALE ERKENNBAR, WINDFELD VERSTAERKT SICH, UNRUHIGE LOKALE ENTWICKLUNG, LOKALES MUSTER PASSEND ZU EINER KALTFRONT, LOKALES MUSTER PASSEND ZU EINEM FRONTDURCHGANG, WARME UND FEUCHTERE LUFT ERKENNBAR, STARKER DRUCKFALL, DRUCKFALL ERKENNBAR, STARKER DRUCKANSTIEG, DRUCKANSTIEG UND RUHIGERE ENTWICKLUNG, WINDSITUATION ENTSPANNT SICH, KEIN MARKANTES LOKALES WETTERSIGNAL, LOKALE ENTWICKLUNG NICHT EINDEUTIG; ohne 3-h-Druckhistorie: NOCH NICHT GENUEGEND DATEN.
- Fehlende Eingaben ueberspringen abhaengige Regeln; keine erfundenen Werte. Auswertung ausschliesslich aus der 36-h-RAM-Historie.
- Temporaerer Demo-Modus nur bei TESTDATEN (20-s-Zyklus ueber alle Meldungen).

Grenzen: Einsatzgebiet Nord- und Ostsee, Schwellwerte sind vorlaeufige Bordheuristiken und nicht validiert; nur lokale Messmuster, keine Frontlage, keine amtliche Warnung oder Vorhersage. Amtliche Seewetterberichte bleiben massgeblich. Genaue Schwellwerte: AI_WORKING_STATE.md.

Offen: Validierung gegen reale Messungen und DWD-Berichte, Schwellwert-Tuning, NMEA 2000/HALMET, persistente Historie, raeumliche Wetterdaten, amtliche Warnungen.

Schutzregel: Layout, Informationshierarchie, vorsichtige Wortwahl, numerische Belegzeilen und DAY/NIGHT nur nach ausdruecklicher Freigabe aendern.
## Architekturgrenze HALMET / DISPLAY (freigegeben 2026-10-07)

- HALMET: Sensorerfassung, Kalibrierung, Linearisierung, Filterung, Plausibilität, Einheitenumrechnung, persistente Kalibrierdaten (Tanks, Drehzahl, künftige Sensoren). Alleinige Wahrheitsquelle; nur Rohdaten und kalibrierte Messwerte verlassen HALMET.
- DISPLAY: UI, Graphen, 36-h-Historie, Trends, Wetterinterpretation und -muster, Meldungen, Kalibrierdialoge und -statusanzeige. Keine Kalibrierwerte oder Koeffizienten im DISPLAY.
- Wetter bleibt DISPLAY-Funktion; HALMET liefert nur kalibrierte Livewerte (Druck, Temperatur, Feuchte, TWS, Böe, TWD/TWA).
- Kalibrierablauf (künftig): DISPLAY fordert an, HALMET kalibriert, speichert und bestätigt, DISPLAY lädt Metadaten neu.
- Bekannte Schuld: feste Tankkapazität im DISPLAY ist vorläufig und soll künftig von HALMET kommen.
- Schutzregel: Sensorverarbeitung -> HALMET, Interpretation und Darstellung -> DISPLAY. Details: AI_WORKING_STATE.md.