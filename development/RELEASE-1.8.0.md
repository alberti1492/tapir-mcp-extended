# Tapir 1.8.0 – erweiterte Elementsteuerung (lokaler Entwicklungsbuild)

## Ergebnis und Abnahmezustand

Neunzehn zusätzliche Befehle, zusammen 316 Tapir-Befehle im erzeugten Katalog.
Die geprüfte Typmatrix umfasst 60 Strukturen mit 514 schreibbaren Felddefinitionen;
eine Felddefinition ersetzt keinen Laufzeitnachweis ihrer Wirkung.
Der Quellstand baut auf unserer lokalen Erweiterung von main, Basis
`1a48a26ddd7d526a1e171f6a070f507fa5be47e4`, auf. Er ist kein offizielles
Upstream-Release. Die bisherigen 1.7.2-Modellprüfungen zertifizieren 1.8.0 nicht.
Der laufende Archicad-Prozess und sein Modell werden für diese Entwicklung nicht
ersetzt, geschlossen oder verändert.

**Die Forderung nach sämtlichen Einstellungen ist damit noch nicht vollständig
umgesetzt.** Die unten genannten Geometrie- und Bibliotheksfälle benötigen weitere
Implementierung und Modelltests. Dieser Stand macht diese Lücken sichtbar und
stellt zusätzliche konkrete API-Zugänge bereit; er ist keine Produktionsfreigabe.

## Ergänzung: GDL, Variantensichtbarkeit und Räume

Zehn weitere Endpunkte sind im selben 1.8.0-Stand integriert:
`CreateGDLObjects`, `GetLibraryPartDefinition`, `UpdateGDLScripts`,
`GetViewDesignOptions`, `SetViewDesignOptions`, `OpenNavigatorView`,
`GetZoneSettings`, `SetZoneSettings`, `GetZoneLabelingSettings`,
`SetZoneLabelingSettings`. `CreateZones.nativeParameters` ergänzt die Erstellung.
Variantenkombinationen werden über gespeicherte Ausschnitte sichtbar geschaltet;
`IsVisibleByDesignOption` ergänzt die Elementfilter. Der bestehende Befehl zum
Setzen aktiver Optionen prüft nun API-Fehler und den Rücklesewert.

[Verträge, Beispiel-Tisch, Raumstempelgrenzen und Auswertungsstatus](AUTHORING-1.8.0.md)
sind separat dokumentiert. Auch diese Erweiterung ist noch nicht im Modell getestet.
Native Auswertungsschemata mit freien Kriterien/Spalten werden nicht erstellt;
vorhandene Ansichten können geöffnet und vorbereitete Publisher-Sätze ausgegeben werden.

## Neue Befehle (jeweils Namespace TapirCommand)

| Befehl | Eingabe | Funktion |
|---|---|---|
| `GetNativeToolDefaults` | `elementTypes` | Werkzeugvorgaben für Stair, Railing, CurtainWall, einschließlich gebundener Komponenteneinstellungen |
| `SetNativeToolDefaults` | `toolSettings` | Partielle Änderungen dieser Vorgaben für nachfolgende Erstellung; vorhandene Elemente bleiben erhalten |
| `GetElementGeometry` | `elements` | Treppenlinien und beide Begrenzungen, Geländerreferenz, Fassaden-Segmentkonturen, Dachpolygone sowie Schalenprofile/-konturen und Formparameter |
| `SetElementGeometry` | `elementsWithGeometry` | Geometrie und bestehende Treppenkanten/-knoten gezielt ändern, einschließlich verfügbarer zValue- und Wende-/Podesteinstellungen |
| `GetAssemblySegmentSettings` | `elements` | Alle bestehenden Stützen-/Trägersegmente, Längenschemata und Schnitte auslesen |
| `SetAssemblySegmentSettings` | `elementsWithSegments` | Querschnitte, Verjüngung, Profilzuweisung, Materialien, Bekleidung, Segmentlängen und Schnittwinkel ändern |

| `GetProfileSettings` | `attributeIds` | Profilanker, Streckzonen, Bemaßungswerkzeuge, Modifikatornamen, Definitionen und berechenbare Werte lesen |
| `SetProfileSettings` | `profilesWithSettings` | Streckzonen setzen/löschen, Anker und Projektionswerkzeuge anlegen/ersetzen, Namen ändern, Kantenversatz-Modifikatoren ergänzen |
| `SplitAssemblySegments` | `elementsWithSplits` | Ein homogenes, nicht profiliertes Stützen-/Trägersegment anhand eines Anteils teilen; vorhandene IDs, Schnitte und gesamte zugewiesene Länge bewahren |

`results` enthält ein Ergebnis pro Eingabeelement. Erfolgreiches Lesen liefert
`settings`; beim Schreiben enthält dies die zurückgelesenen Einstellungen.
`SplitAssemblySegments` liefert statt `settings` die bestätigte Segmentanzahl.
Dieser Befehl prüft zusätzlich alle Segmente, Schnitte, Längenschemata und IDs.
Die übrigen neuen Schreibbefehle wenden die angeforderte Änderung zur Kontrolle nochmals **nur im
Speicher** auf die Rücklesedaten an. Bleibt eine Differenz, wird ein Fehler mit
`actualSettings` ausgegeben. Die bereits angeforderte API-Änderung kann teilweise
wirksam sein: vor Wiederholung prüfen. Ein Fehlschlag ist keine Zusage eines
Rollback über mehrere unabhängige Eingaben. Unveränderte Werte sind No-ops.

Auch `ModifyStairs`, `ModifyRailings` und `ModifyCurtainWalls` prüfen ab diesem
Stand den Rücklesewert ihrer nativen Einstellungen. API-Erfolg mit unveränderten
GDL-Paneeldicken wird dadurch nicht mehr als bestätigte Parameteränderung
zurückgegeben. Der generische ältere Endpunkt `SetDetailsOfElements` hat noch
keine entsprechende vollständige Rückleseprüfung.

## Fassaden: System, Segmente und Bibliotheksteile

- Systemweite Rahmen-/Paneelklassen gehören zum Hauptobjekt (`CurtainWall`).
- Platzierte Raster und Musterzellen gehören zu den Segmenten
  (`CurtainWallSegment`): deren GUIDs mit
  `GetSubelementsOfHierarchicalElements` bestimmen. `GetDetailsOfElements` liefert
  für Segmente jetzt auch `nativeSettings.curtainWall`. `ModifyCurtainWalls`
  akzeptiert die Segment-Einstellungen und setzt beim Rastergrößenwechsel den
  Segmentzähler `patternCellNum` passend zur vollständigen Zellspezifikation.
- `GetElementGeometry` liefert Segmentkonturen in lokalen 2D-Koordinaten und
  `coordinateSystem` mit Besitzer, Anfang, Ende, Raster-/Bogenursprung,
  Extrusionsvektor und Segmenttyp. Diese Kontextdaten sind nicht schreibbar.
- Höhenänderungen bestehender Fassaden werden über passende Konturen des
  jeweiligen Segments vorbereitet, nicht über das Erstellungseingabefeld
  `CurtainWall.height`. Die direkte Höhen-/Winkeländerung bleibt verweigert.
- GDL-basierte Paneele, Rahmen und Geländer-/Treppenbauteile haben zusätzlich
  Bibliotheksparameter. Dafür bestehen `GetGDLParametersOfElements` und
  `SetGDLParametersOfElements`. Parametername, Typ, Schreibbarkeit und wirksame
  Geometrie müssen für das tatsächlich verwendete Bibliotheksteil geprüft werden.
  Keine universellen, erfundenen GDL-Parameternamen werden vorausgesetzt.

## Geometrievertrag

- Projektkoordinaten und Höhen in Metern. Arc-Winkel in Radiant. Das ältere
  Erstellungseingabefeld `CurtainWall.angle` hat SDK-spezifische Konventionen und
  ist nicht durch die neue Konturschnittstelle ersetzt.
- `settings` von GetElementGeometry wird als `geometry` von SetElementGeometry
  übergeben; Element-GUID separat beibehalten.
- Treppenfelder: `baseline`, `walkingLine`, `customWalkingLine`,
  `centerWalkingLine`, `boundaries.0` (links), `boundaries.1` (rechts).
  Nicht vorhandene Linien werden nicht als editierbare leere Polygone ausgegeben.
- Polylinien: `coordinates`, optionale `arcs`, `polygonEnds`, bei Treppen auch
  `edges` und `vertices`. Koordinaten-, Kanten- und Knotenzahl bleiben erhalten.
  Element-/Unterelement-/Kontur-IDs bleiben geschützt. Kein opaker Speicherexport.
- Verfügbare Treppenkanten-/Knotenfelder sind typisiert; IDs werden nicht
  überschrieben. Automatisch berechnete Linien können durch Archicad wieder
  hergestellt werden; die Rückleseprüfung meldet diese Abweichung.
- Bei Stützen/Trägern werden vorhandene Segmente, `cuts` und `schemes` über
  nullbasierte Indizes partiell bearbeitet. Segment- oder Schnittanzahl wird nicht
  verändert; die explizite Teilung erfolgt nur mit `SplitAssemblySegments`. `profileAttr` ist ein Profilattribut im aktuellen Projekt.
- Batch-Aufrufe sind nach Elementtyp vorzubereiten. Unbekannte oder geschützte
  Felder sowie nicht bearbeitbare/gesperrte Elemente werden abgewiesen.

## Zusätzlich integrierte Profil- und Geometriekontrolle

**Profil-Manager:** `GetProfileSettings` gibt die stabilen Parameter-, Setup-,
Anker-, Schraffur- und Bemaßungs-IDs aus. Numerische Ankertypen entsprechen dem
SDK: 1=Schraffurknoten, 2=Schraffurkante, 3=fixer Punkt, 4–7=Ecken der Bounding-Box,
8–11=linker/rechter/unterer/oberer Streckbereich. Schraffurindizes sind lokal und
werden über die SDK-Geometrieauflösung geprüft. Modifikatorwerte werden mit
`ProfileVectorImageOperations::CalculateParameterValue` berechnet, sofern möglich.
`SetProfileSettings` akzeptiert `stretch`, `anchors`, `dimensionTools`,
`parameterNames`, `newEdgeOffsetParameters`. Neue Modifikatoren benötigen eine
benannte Parameter-ID, Setup-ID, ein zugehöriges Bemaßungswerkzeug und vorhandene
Schraffurkanten. Definitions-IDs müssen vom Aufrufer als eindeutige UUIDs erzeugt
werden. Projektionen: `horizontal`, `vertical`, `angle` (Radiant), `nominal`.
Bestehende Definitionen werden erhalten; keine beliebige Löschung oder numerische
Modifikator-Solverfunktion. Profilattribute wirken auf alle Bauteile, die dieses
Profil verwenden; Änderungen sind nicht als Modell-Undo-Batch gekapselt.

**Segmentteilung:** `SplitAssemblySegments` erwartet `elementId`, `index` und
`fraction` (exklusiv zwischen 0 und 1), einen Eintrag pro Element. Aus einem
Segment entstehen zwei gleichartige Querschnitte. Feste Längen bzw. proportionale
Längenanteile werden im gewählten Verhältnis aufgeteilt, bestehende Schnitte
bleiben erhalten; der neue innere Schnitt ist horizontal. Der neue Segment-GUID
wird von Archicad vergeben. Voraussetzungen: N Segmente, N Längenschemata,
N+1 Schnitte, keine eigenen Profil-Memo-Datensätze, Zielsegment homogen und ohne
Komplexprofil. Verjüngte/profilierte Teilung, Zusammenführen und Löschen bleiben
offen. Grundlage ist das AC29-SDK-Beispiel `Element_Modify_ChangeParameters.cpp`.

**Dächer:** `geometry.roofContour` für Einzel-/Mehrflächendächer;
`geometry.roofPivot` nur für Mehrflächendächer. Bestehende Punkt- und Konturzahlen
bleiben erhalten. Dachneigung/-aufbau weiter über die vorhandenen Dachbefehle.

**Schalen:** `shellShapes` mit Index 0 für extrudierte/rotierte Schalen,
Index 0 und 1 für Regelschalen; `shellContours` für bestehende Außen-/Lochkonturen.
Konturpolygone liegen im lokalen 2D-System ihrer `plane`. `shellBasePlane` setzt
die Basistransformation; `shellIsFlipped` die Dickenrichtung. Formparameter:
`extrudedShell` (Extrusionsvektor, Startpunkt, Profilrichtung, Winkel),
`revolvedShell` (Rotations-/Verzerrungswinkel, Achsebene, Segmentierung),
`ruledShell` (beide Profilebenen, Morphingregel). Matrizen sind 3×4 in `tmx`,
partiell über Schlüssel 0–11 änderbar. Singuläre Ebenen werden verworfen.
Schalenklasse, Topologie-IDs, Anzahl der Profile/Konturen und neue Löcher bleiben
geschützt. Die Endpunkte bearbeiten vorhandene Schalen; `CreateShells` ist noch
nicht implementiert. Rand-/Kantenmaterialien sind dadurch noch nicht vollständig
erreichbar. Erfolgreiche Kompilierung ersetzt keine geometrische Modellabnahme.

## Konkrete Beispiele

Werkzeugvorgaben lesen:

```json
{"elementTypes":["Stair","Railing","CurtainWall"]}
```

Vorgabe für künftige Geländer setzen:

```json
{"toolSettings":[{"elementType":"Railing","parameters":{"defSegment":{"height":1.10}}}]}
```

Stützensegment verjüngen (existierende Segmentnummer, Maße in Metern):

```json
{"elementsWithSegments":[{"elementId":{"guid":"00000000-0000-0000-0000-000000000000"},"settings":{"columnSegments":[{"index":0,"parameters":{"assemblySegmentData":{"isHomogeneous":false,"nominalWidth":0.4,"nominalHeight":0.4,"endWidth":0.3,"endHeight":0.3}}}]}}]}
```

Die Beispiel-GUID ist ein Platzhalter. Vor Änderungen reale IDs und Einstellungen
lesen. Konkrete Konturen und Raster müssen aus der gewählten Segmentgeometrie
berechnet werden; keine willkürliche 2D-/3D-Achszuordnung annehmen.

## Noch offen für vollständige Kontrolle

1. Freie Fassaden-Gridmesh-Topologie mit neuen Knoten, Zellen, Öffnungen und stabilen
   Beziehungen zu individuellen Paneel-/Rahmenänderungen.
2. Anzahl und Topologie bestehender Treppenlinien, -begrenzungen und Geländerzüge
   ändern; neue IDs gemäß SDK mit 0 anlegen und Regeneration nachweisen.
3. Nicht vorhandene benutzerdefinierte Treppenlinien neu anlegen. Der neue Befehl
   bearbeitet vorhandene Linien; er erzeugt keine fehlenden Datenstrukturen.
4. Semantische Höhen-/Neigungsänderung kompletter mehrteiliger Fassaden mit
   Transformation sämtlicher Segmentkonturen und Erhalt von Sonderfällen.
5. Vollständige, bibliotheksspezifische GDL-Steuerung einschließlich Parameterskripten
   und Nachweis der resultierenden Geometrie, z.B. bei Paneeldicke.
6. Assoziative Geländer-Hosts: bisher keine geeignete öffentliche Schreibstrecke in
   den geprüften AC29-Headern gefunden; keine vorgetäuschten Verbindungen.
7. Profilmodifikatoren vollständig lösen, bestehende Setup-Definitionen austauschen
   und gezielt löschen; neu hinzugekommen sind Anker, Streckbereiche,
   Projektionswerkzeuge und zusätzliche Kantenversatz-Definitionen.
   Eigene Modifikatorwerte pro Bauteil und profilierte/verjüngte Segmentteilung
   bleiben offen. Trägeröffnungen sind bereits über `ModifyBeams.holes` erreichbar.
8. Neue Schalen erstellen, Konturen/Öffnungen ergänzen, Rand-/Kantenparameter und
   komplexe Dachflächen-Beziehungen vollständig steuern.
9. Laufzeittests der neuen Endpunkte, Rückgängig/Wiederholen, Favoriten-/Bibliotheks-
   varianten und Teamwork. Keine Freigabe allein aus erfolgreicher Kompilierung.

## Welche anderen Bauteile mehr Kontrolle brauchen

| Priorität | Bauteil | Begründung und Stand |
|---|---|---|
| 1 | Profil-Manager | Größter gemeinsamer Hebel für Wände, Stützen, Träger und Bauteilquerschnitte: Modifikatoren, Referenzanker, Streckbereiche und materialweise Geometrie. Neue Profilbefehle ergänzen Anker, Streckzonen und Kantenversatz-Definitionen. Vollständiger Solver noch offen. |
| 1 | Stützen/Träger | Segmentierte, geneigte, verjüngte und profilierte Querschnitte sowie Schnitt-/Längenschemata; vorhandene Segmente sind in 1.8.0 zusätzlich erreichbar. Homogene Segmente jetzt teilbar; profilierte/verjüngte Topologie und Bauteilmodifikatoren offen. Trägeröffnungen bestehen bereits in ModifyBeams. |
| 2 | Dächer/Schalen | Konturen, Löcher, Bögen, Mehrfachflächen, Randwinkel und Schichtaufbauten gemeinsam steuern; Konturen/Profilkurven und Schalenformparameter jetzt zusätzlich gebunden; neue Topologie und volle Randkontrolle offen. |
| 2 | Wände und Öffnungen | Komplexprofile, Bezugslinie, Mehrschichtaufbau, Geschossbindung und Öffnungsabhängigkeiten müssen zusammenpassen. |
| 2 | Decken/Freiflächen | Aussparungen, Randtypen und Punkthöhen; Topologieänderung und Erhalt abhängiger Elemente prüfen. |
| 3 | Morph/SEO | Freie Geometrie und boolesche Beziehungen für Sonderfälle; keine Ersatzlösung für steuerbare native Bauteile. |
| 3 | Objekte/Fenster/Türen | GDL-Parameter, Host-/Laibungsabhängigkeiten und Auswertung von Parameterskripten statt bloßer Bounding-Box-Steuerung. |

## Öffentliche API-Grundlage

- [Element Manager](https://graphisoft.github.io/archicad-api-devkit/group___element.html):
  ACAPI_Element_GetMemo, Change/ChangeExt, GetDefaults, ChangeDefaults/ChangeDefaultsExt.
- [Curtain Wall Segment](https://graphisoft.github.io/archicad-api-devkit/struct_a_p_i___c_w_segment_type.html):
  separate Segmentkonturen/-muster; kein bloßer Hauptobjekt-Parameter.
- [Profile attribute](https://graphisoft.github.io/archicad-api-devkit/struct_a_p_i___profile_attr_type.html)
  und [Attribute Management](https://graphisoft.github.io/archicad-api-devkit/group___attribute.html):
  GetDefExt/CreateExt und ProfileVectorImage-Daten.

Der tatsächliche Typ-/Feldabgleich erfolgt gegen die lokal gespeicherten
DevKit-Header 29.3000 und die Kompilierung gegen 29.3000 und 30.3000. Die
Online-Dokumentation kann eine neuere Version zeigen; sie ersetzt diesen Abgleich
nicht. Der verbindliche aktuelle Prüfstand steht in VALIDATION-1.8.0.json.
