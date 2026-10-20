# AC29 Modelltests (16.10.2026)

Testumgebung: Archicad 29 CHE 5101, lokales Einzelprojekt `TapirNativeTest.pln`, selbst gebautes Tapir 1.7.2 auf dem dokumentierten main-Snapshot. Produktionsprojekt nicht bearbeitet. Installiertes Tapir 1.7.1 ist unter `dist/backup-installed-1.7.1.bundle` gesichert.

Die ersten Modelltests fanden drei Fehler, die reine Codec- und Schematests nicht erkennen konnten:

- Archicad liefert `Stair.treadDepth = 0` bei automatisch berechneter Auftrittstiefe. Die Prüfung akzeptiert diesen Zustand jetzt.
- Eine gerade Geländerreferenz kann einen internen Bogeneintrag mit Winkel 0 enthalten. Die lesbare Schreibprojektion lässt diese Platzhalter weg; ein unveränderter Durchlauf ersetzt sie nicht.
- Direkte Änderungen von `CurtainWall.height` werden von `ACAPI_Element_Change` ohne Wirkung quittiert. Höhe und Winkel sind laut SDK Eingabefelder. Dieser Endpunkt verweigert abweichende Werte für bestehende Fassaden ausdrücklich. Erstellung mit Höhe funktioniert. Die Bearbeitung der Segmentkonturen für spätere Höhen-/Neigungsänderungen bleibt offen.

Die vollständige aktuelle Ergebnisliste steht in `live-ac29-resumed.json`. `live-ac29-report.json` dokumentiert den ursprünglichen Fehler und die erstmals erzeugten Element-IDs. Eine erfolgreiche kleine Prüfreihe zertifiziert nicht sämtliche 417 angebotenen Felder, Bibliotheksteile, Materialien, Favoriten oder komplexen Topologien.

## Aktueller Prüfstand

- 38 von 38 Basisprüfungen erfolgreich, einschliesslich aller drei Datendurchläufe und expliziter Ablehnung der Fassadenhöhenänderung.
- 12 von 15 zusätzlichen Prüfungen erfolgreich. Treppenbelag-Dicke und Sichtbarkeit des Geländer-Obergurts lassen sich am Unterelement ändern und wiederherstellen; die Besitzer bleiben erhalten.
- GDL-Fassadenpaneel: angeforderte Dicke 0.035 m wird trotz Erfolgsmeldung nicht übernommen (weiterhin 0.02 m).
- Fassadenraster: Änderung des Hauptmusters von 1.2 auf 1.5 m wird von Archicad abgewiesen; damit scheitert auch die zugehörige Ausleseprüfung. Ausgangszustand wurde wieder bestätigt.
- Rückgängig/Wiederholen, komplexe Geometrien und umfassende Feldabdeckung bleiben ungeprüft. Der Testbuild ist noch keine freigegebene Produktionsversion.
- Nur die vom Benutzer geöffnete Testinstanz weiterverwenden; keine zusätzlichen Instanzen starten.
