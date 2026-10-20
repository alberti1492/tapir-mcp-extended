# Tapir 1.8.0: GDL, Variantenansichten, Räume und Auswertungen

Lokaler Entwicklungsstand, kein offizielles Upstream-Release. Alle neuen Endpunkte
sind für AC29+ registriert. Quellcode-/Schema-/Buildtests sind kein Nachweis ihrer
Wirkung im Modell. Die laufende AC29-Instanz mit Tapir 1.7.2 bleibt unverändert.

## GDL-Bibliotheksteile mit parametrischen Skripten

- `CreateGDLObjects`: mehrere neue Objekte in der eingebetteten Bibliothek,
  Unterordner `Tapir Objects`. Objektname darf nicht existieren; kein Überschreiben.
- `GetLibraryPartDefinition`: geladene Definition über `libraryPartIndex` lesen,
  inklusive zugänglicher Skripte und skalarer Parameter. Arrayparameter werden
  vorerst nur mit Dimensionen beschrieben. Geschützte Skripte können unlesbar sein;
  `scriptReadErrors` macht dies sichtbar.
- `UpdateGDLScripts`: nur übergebene Skriptsektionen ändern und zurücklesen.
  Diese Definition wirkt auf alle Instanzen. Fehler können Teiländerungen hinterlassen.

Skriptfelder: `master`, `script2D`, `script3D`, `parameters`, `interface`,
`properties`. Die Parametertabelle enthält Namen, Typ, Beschreibung und Standardwert.
Unterstützte skalare Typen: Integer, Length, Angle, RealNumber, Boolean, String,
Material, BuildingMaterial, PenColor, FillPattern, LineType, Profile.
`a` und `b` stehen separat; fehlt der Höhenparameter `zzyzx`, wird er mit 1 m ergänzt.
Maximal 64 skalare Parameter einschließlich `zzyzx`; Arrays, Dictionaries, Migration und binäre Vorschaubilder werden nicht neu erzeugt.

Die native Erzeugung verwendet die AC29/30-API `ACAPI_LibraryPart_Create`,
`AddSection`, `GetSect_ParamDef`, `Save`. `Save` wird nach erfolgreichem Start auch
bei einem Zwischenfehler aufgerufen, um die temporäre SDK-Datei zu schließen.
Die Funktionen sind in den SDKs noch verfügbar, aber als Legacy markiert; späterer
Umstieg auf `ACAPI::Library::GSMObject` ist vorzusehen. Ein externes Designer-Add-on
ist hierfür nicht erforderlich.

Erfolgreiche Erstellung prüft A/B und die Parameterstandardwerte sowie die
übergebenen Skripte durch Rücklesen. `scriptsVerified`/`defaultsVerified` bestätigen
Persistenz. **`gdlExecutionVerified: false`** bleibt ausdrücklich gesetzt: kein
GDL-Syntax-/Regenerationsnachweis ohne Modelltest. Bei einem Timeout erst nach Name
und Bibliotheksindex suchen; ein erneuter Erstellungsversuch darf keine Duplikate
produzieren. Bestehende Parameter und Objektinstanzen werden über die vorhandenen
`GetGDLParametersOfElements`/`SetGDLParametersOfElements` gesteuert. Das neue
Skriptupdate erweitert nicht nachträglich die Parametertabelle einer Definition.

`archicad-addon/Examples/manual_tests/parametric_table.json` ist ein vorbereiteter,
noch nicht in Archicad ausgeführter Test: A/B, Höhe, Plattenstärke, Beinquerschnitt,
Material und 2/4/6/8 Beine. Die Anzahl wird im Parameterskript angeboten, die
Geometrie durch Schleifen im 3D-Skript erzeugt. Für die Abnahme sind mehrere Größen
und Beinzahlen, Grundrissdarstellung und dauerhaft gespeicherte Definition zu prüfen.

## Varianten tatsächlich anzeigen

1. Varianten und Elemente mit vorhandenen Design-Option-Befehlen anlegen/zuordnen.
2. Mit `SetActiveDesignOptionsInCombinations` die gewünschte Auswahl einer
   Kombination zusammenstellen. Pro Variantenset gelten die Archicad-Regeln.
3. `SetViewDesignOptions` setzt einen bestehenden gespeicherten Navigator-Ausschnitt
   auf `MainModelOnly` oder `Standard` mit `combinationId`. Rückleseprüfung inklusive.
4. `OpenNavigatorView` öffnet diesen Ausschnitt und wendet dessen Einstellungen an.
5. `FilterElements`/Elementabfragen können den neuen Filter
   `IsVisibleByDesignOption` verwenden, um die Sichtbarkeit im aktiven Zustand zu prüfen.

`GetViewDesignOptions` unterscheidet MainModelOnly, Standard, Custom und Missing.
Eine Ausschnittänderung allein aktiviert den Ausschnitt nicht. Die Schnittstelle
ersetzt keinen frei erfundenen Eye-Toggle am ungespeicherten aktuellen Fenster.
Bei Bedarf vorhandene Navigatorbefehle zum Anlegen eigener Ausschnitte verwenden.
Live-Abnahme: zwei Varianten mit unterscheidbaren Bauteilen, Kombination A/B und
Hauptmodell umschalten; anschließend sichtbare GUIDs und unveränderte Gesamtzahl
prüfen. `SetActiveDesignOptionsInCombinations` wertet nun den API-Fehler aus und prüft
die tatsächlich aktiven Varianten durch Rücklesen.

## Raumwerkzeug und Beschriftung

- Bestehend: `CreateZones` (manuell oder automatische Ermittlung um Referenzpunkt),
  `GetZoneBoundaries`, `UpdateZones`, Raumkategorien, Eigenschaften und Mengen.
- `CreateZones.nativeParameters` ergänzt die gebundenen API_ZoneType-Einstellungen.
- `GetZoneSettings`/`SetZoneSettings`: Name, Nummer, Höhe, Basis-/Oberkanten-Offsets,
  Bodenaufbau, Flächenabzug, Kategorie, Stempelposition/-rotation/-größe, Stifte,
  Füllung, Material, Geschossbindung, Referenzpunkt und Füllungsursprung.
  Höhen/Offsets beziehen sich auf das Heimatgeschoss; dieses wird separat ausgegeben.
- Manuelle Polygone sind mit unveränderter Punkt-/Konturzahl und vorhandenen IDs
  editierbar. Automatische Räume behalten ihren Erstellungsmodus; Referenzpunkt
  ändern und anschließend gesammelt mit `UpdateZones` neu berechnen.
- Klassischer Raumstempel: verwendetes Bibliotheksteil wird als `libraryPartIndex`
  ausgegeben, GDL-Parameter über bestehende GDL-Befehle. Schrift-/Layoutparameter
  sind abhängig vom konkreten Stempel, keine universellen Parameternamen erfinden.
- Automatische Raumbeschriftung ist eine getrennte Funktion:
  `GetZoneLabelingSettings`/`SetZoneLabelingSettings` steuern Ein/Aus und das
  Beschriftungsfavorit für künftige Räume. Vorhandene Etiketten bleiben erhalten.

**Noch keine volle Unterstützung bestätigt:** unabhängiger Wechsel zwischen
manuell/automatisch, freie Polygontopologieänderung, Stempelbibliothek direkt
umhängen, sämtliche stempelspezifischen GDL-/Label-Varianten und korrekte
Flächen-/Volumenregeneration benötigen Erweiterungen bzw. Live-Abnahme.

## Listen und Auswertungen

| Vorgang | Tatsächlicher Stand |
|---|---|
| Mengen/Eigenschaften als Datensätze lesen | Vorhanden: `GetQuantitiesOfElements`, `GetPropertyValuesOfElements` und Element-/Komponentenabfragen |
| Eigene Raum-/Bauteilliste als CSV/XLSX berechnen | Aus den gelesenen Daten außerhalb Archicad möglich; dadurch entsteht kein natives Archicad-Auswertungsschema |
| Vorhandene Auswertungen finden | Navigatorbaum/-ansichten lesen |
| Vorhandene gespeicherte Auswertungsansicht anzeigen | Neu über `OpenNavigatorView`; Live-Abnahme ausstehend |
| Vorbereitete Ausgabe exportieren | `PublishPublisherSet` führt einen vorhandenen Publisher-Satz aus; dessen enthaltene Ansichten, Formate und Pfade bestimmen die Ausgabe |
| Native Auswertungsschemata mit Kriterien, Feldern, Sortierung und Summen erstellen/bearbeiten | Keine entsprechende Tapir-Schnittstelle im geprüften Stand; kein vollständiger öffentlicher Schreibweg in den geprüften SDK-Headern gefunden |

Alte `ACAPI_OldListing_*`-Funktionen betreffen klassische Listendaten und sind kein
Beleg für vollständige Unterstützung moderner interaktiver Auswertungsschemata.
Ein CSV/XLSX-Export darf nicht als native Archicad-Auswertung bezeichnet werden.

## Primäre API-Grundlagen

- [Library Part Management](https://graphisoft.github.io/archicad-api-devkit/group___library_part.html)
- [DesignOptionCombinationViewSettings](https://graphisoft.github.io/archicad-api-devkit/class_a_c_a_p_i_1_1_design_options_1_1_design_option_combination_view_settings.html)
- [ZoneLabelingSettings](https://graphisoft.github.io/archicad-api-devkit/class_a_c_a_p_i_1_1_zone_labeling_settings.html)

Verbindlich sind die lokalen AC29/30-Header und die überprüfte Befehlsdefinition;
Online-Dokumentation allein ist kein Implementierungs- oder Modelltestnachweis.
