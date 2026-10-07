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
