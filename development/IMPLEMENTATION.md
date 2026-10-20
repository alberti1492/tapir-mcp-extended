# Tapir: native Fassaden, Geländer und Treppen

Aktueller zusätzlicher Entwicklungsstand: [RELEASE-1.8.0.md](RELEASE-1.8.0.md).
Dieses Dokument beschreibt die zugrunde liegende 1.7.2-Schnittstelle und ihre damaligen Tests.

Arbeitsstand auf Basis von `main`, Commit `1a48a26ddd7d526a1e171f6a070f507fa5be47e4`.
Eigener lokaler Branch: `feature/hierarchical-elements`. Neue Funktionen ab Archicad 29.

## Umfang

Die API-Matrix in [API-MATRIX.md](API-MATRIX.md) und die geprüfte Feldliste
[native-element-bindings.json](native-element-bindings.json) sind die Grundlage.
Die Liste umfasst 48 API-Strukturen. Aus ihr werden explizite C++-Bindings,
JSON-Schemas und Tests erzeugt. Es werden keine Speicherabbilder übertragen.

- `CreateRailings`: native Geländer mit Referenzpunkten, Bögen, Höhen je Punkt,
  Favoriten und verschachtelten Komponenteneinstellungen.
- `CreateStairs`, `CreateCurtainWalls`: vorhandene Eingaben bleiben gültig;
  zusätzliche Einstellungen über `nativeSettings`.
- `ModifyStairs`, `ModifyRailings`, `ModifyCurtainWalls`: partielle Änderungen
  an Haupt- und Unterelementen, in Arrays zusammengefasst.
- `GetDetailsOfElements`: zusätzliche `nativeSettings` und `nativeMetadata`.
- `SetDetailsOfElements`: dieselbe Änderungslogik über
  `details.typeSpecificDetails.nativeSettings`.
- Fassaden: Raster einschließlich Teilungslogik, Musterzellen, Rahmen- und
  Paneelklassen ändern oder neue Klassen am Ende anfügen.
- Treppen: Grundparameter, Regeln, Lauflinie, Geschossbezug, Tritt-/Setzstufen,
  Tragstrukturen einschließlich Monolith- und Wangenparametern und Darstellung.
- Geländer: Knotenvorgaben, Segmentvorgaben, Verteilung, Pfosten, Füllungen,
  Handläufe/Gurte und deren Enden und Verbindungen.

`nativeSettings` verwendet dieselbe Form beim Lesen, Erstellen und Ändern:

```json
{
  "elementType": "Stair",
  "parameters": {
    "flightWidth": 1.5,
    "tread": {"0": {"thickness": 0.04}},
    "rules": {"riserHeightMinApplied": true, "riserHeightMinValue": 0.15}
  }
}
```

Feste API-Arrays werden als Objekte mit numerischen Schlüsseln abgebildet.
Bei Treppen bedeutet `0` Lauf und `1` Podest. Bei Tragstrukturen lautet die
zweite Ebene: `0` links, `1` rechts, `2` unter dem Lauf.
Enumwerte sind die exakten DevKit-Namen. Distanzen: Meter. Winkel: Radiant.
Attribut- und Bibliotheksindizes beziehen sich auf das aktuelle Projekt.
Unbekannte zukünftige Enumwerte werden nicht als schreibbare Werte ausgegeben.

### Bestehende Elemente ändern

```json
{
  "elementsWithSettings": [
    {
      "elementId": {"guid": "GUID-DES-ELEMENTS"},
      "nativeSettings": {
        "elementType": "Railing",
        "parameters": {"defSegment": {"height": 1.1}}
      }
    }
  ]
}
```

Dieses Beispiel gehört zu `TapirCommand.ModifyRailings`. Für einen bestehenden
Handlauf wird dessen GUID und `elementType: RailingHandrail` verwendet; die
Parameter umfassen dann beispielsweise `height` und `horizontalOffset`.

Bei Erstellung bleiben die bisherigen Pflichtfelder erhalten. `nativeSettings`
wird nach Favorit und bisherigen Eingaben angewendet und hat bei Überschneidungen
Vorrang. Beim Bearbeiten ändern sich nur die angegebenen Felder. Bereits identische Werte werden ohne Modelländerung bestätigt. Identität,
Besitzbeziehungen und berechnete Zähler werden nicht überschrieben. Klassen-IDs
und Bibliotheksindizes sind davon zu unterscheidende Einstellungen.

### Fassadenraster und Klassen

Im `nativeSettings` einer Fassade gibt es zusätzlich `curtainWall`:

```json
{
  "elementType": "CurtainWall",
  "curtainWall": {
    "frameClasses": [
      {"index": 0, "name": "Rahmen A", "parameters": {"w": 0.06, "d": 0.10}}
    ],
    "primaryPattern": {
      "sizes": [1.20],
      "parameters": {"logic": "APICWSePL_FixedSizes"}
    }
  }
}
```

Bestehende Klassen werden über ihren Arrayindex geändert. Ein Eintrag mit dem
nächsten freien Index fügt eine Klasse auf Grundlage einer vorhandenen Vorgabe
an. Nicht genannte Klassen bleiben bestehen. Eine Änderung der Anzahl von
Rasterzeilen oder -spalten erfordert eine vollständige Beschreibung sämtlicher
neuer Musterzellen. Bei einer Verkleinerung sind auch weiterhin gültige flexible Rasterindizes und ein gültiger endWithID ausdrücklich sicherzustellen; ausgelassene Einstellungen werden nicht stillschweigend ersetzt. Die sechs Zellfelder entsprechen der API und sind in der
Matrix aufgeführt. Ein abgewiesener Aufruf darf nicht als vollständig atomarer
Stapel aller unabhängigen Eingaben verstanden werden: gültige Elemente eines
Stapels können bereits geändert sein; ein Fehler der gesamten Archicad-
Transaktion wird dagegen für sämtliche Eingaben als Fehler zurückgegeben.

### Bibliotheksparameter

Für bibliotheksbasierte Unterelemente werden weiterhin
`GetGDLParametersOfElements` und `SetGDLParametersOfElements` verwendet, sofern
Archicad die entsprechende Parameteröffnung unterstützt. Das Auslesen ist gegen
fehlende Bibliotheksdeskriptoren abgesichert; es greift dann auf die aktiven
Parameterbeschreibungen zurück. Die Modelltests müssen die Unterstützung der
jeweiligen tatsächlich verwendeten Bibliothek nachweisen.

## Bewusste Grenzen und ausstehende Nachweise

- Bestehende Referenzlinien dürfen verschoben und ihre Bögen geändert werden;
  die Anzahl der Referenzpunkte muss erhalten bleiben. Neue Topologie benötigt
  eine gesondert verifizierte Behandlung der IDs und individuellen Anpassungen.
- Eine assoziative Geländeranbindung an Treppen oder Decken wird nicht vorgetäuscht:
  in den geprüften öffentlichen AC29-Headern wurde keine passende Schreib-API
  gefunden. Eigenständige Geländer sind vorgesehen.
- Benutzerdefinierte Treppenumrisse, individuelle Lauflinienkonturen und freie
  Fassaden-Gridmesh-Topologie sind noch nicht als schreibbare Geometrie umgesetzt.
- Geometriekonventionen der Treppen-Kanten-/Knotendaten, Regeneration und Erhalt
  individueller Unterelementanpassungen benötigen reale Archicad-Tests.
- Die Bindung eines Feldes bestätigt noch nicht, dass Archicad jeden Wert in jedem
  geometrischen Zusammenhang annimmt. Archicad kann Werte neu berechnen.
- Windows und Archicad 25–28 wurden lokal nicht gebaut. Die neuen Implementierungen
  sind für ältere Versionen ausgeblendet; deren bisherige Befehle bleiben bestehen.
- Die neue Schnittstelle ist über JSON erreichbar, sobald der Build geladen ist.
  Ein MCP-Client mit zwischengespeicherten Tapir-Definitionen muss diese erneuern;
  die unveränderte Grasshopper-Oberfläche zeigt die neuen Felder noch nicht als
  eigene zusätzliche Eingänge. Spezielle Grasshopper-Komponenten stehen aus.

Dies ist ein Entwicklungsbuild. Er wurde noch nicht in einem Archicad-Modell
abgenommen und ist nicht als vollständige Werkzeugsteuerung zertifiziert.
Die automatische Tapir-Aktualisierung kann einen eigenen Build später wieder
mit einem unveränderten Upstream-Release ersetzen.

## Nachvollziehbar prüfen

```sh
python3 tools/generate_native_bindings.py
python3 tools/generate_addon_docs.py
python3 -m pip install -r archicad-addon/Test/requirements-native-tests.txt
python3 archicad-addon/Test/test_native_schemas.py
```

macOS mit Command Line Tools, CMake und einem passenden Graphisoft-DevKit:

```sh
cmake -S archicad-addon -B /tmp/tapir-build-ac29 -G 'Unix Makefiles' \
  -DAC_VERSION=29 -DAC_API_DEVKIT_DIR=/absolute/path/DevKit29/Support \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build /tmp/tapir-build-ac29 -j 4
python3 tools/test_native_bindings.py /tmp/tapir-build-ac29
```

Der Test der Parameterübersetzung startet Archicad nicht. Er verwendet die echten
DevKit-Typen und die GSRoot-Bibliothek. Der macOS-Build erzeugt Intel- und Apple-
Silicon-Code. Die CI-Datei `native_elements_check.yml` prüft zusätzlich die
reproduzierbare Generierung und die Schemas; ihre Remote-Ausführung wurde hier
nicht ausgelöst.

### Modelltests

Nach dem Laden des Testbuilds eine separate leere Datei `TapirNativeTest.pln`
speichern und deren Archicad-Port verwenden:

```sh
python3 archicad-addon/Examples/manual_tests/test_native_elements.py \
  --port 19724 --project /absolute/path/TapirNativeTest.pln \
  --report /tmp/tapir-native-live-report.json
```

Der Test verweigert Teamworkprojekte, einen abweichenden Dateipfad und bereits
gefüllte Projekte. Er prüft Erstellung, Auslesen, Änderungen, Unterelemente,
3D-Grenzen, einen vollständigen Parameter-Rundlauf und die Zurückweisung einer
unerlaubten Topologieänderung. Seine Elemente bleiben zur visuellen Prüfung
bestehen. Weitere visuelle Tests: L-/U-Treppe mit Podest, gebogene Treppe,
gebogenes/steigendes Geländer, Fassade mit mehreren Segmenten und individuellen
Paneeländerungen; danach Rückgängig und erneut kontrollieren.

Der jeweils tatsächlich erreichte Prüfstand steht in [VALIDATION.json](VALIDATION.json).

## Primärquellen

- [Upstream-Basis](https://github.com/ENZYME-APD/tapir-archicad-automation/tree/1a48a26ddd7d526a1e171f6a070f507fa5be47e4)
- [Graphisoft-DevKit 29.3000](https://github.com/GRAPHISOFT/archicad-api-devkit/releases/tag/29.3000)
- [Graphisoft-DevKit 30.3000](https://github.com/GRAPHISOFT/archicad-api-devkit/releases/tag/30.3000)
- [Öffentliche API-Dokumentation](https://graphisoft.github.io/archicad-api-devkit/)

Die Feldmatrix wurde gegen die heruntergeladenen Header von 29.3000 erstellt;
die Builds gegen 29.3000 und 30.3000 überprüfen die Typen und Feldnamen zusätzlich.

## Modelltests vom 16.10.2026

Siehe [LIVE-VALIDATION.md](LIVE-VALIDATION.md) und `live-ac29-resumed.json`. Erstellung aller drei Haupttypen sowie erste Änderungen wurden in einem separaten AC29-Projekt geprüft. Die 38 Basisprüfungen bestehen nach den Korrekturen. Von 15 zusätzlichen Unterelement-/Rasterprüfungen bestehen 12; die drei offenen Ergebnisse betreffen Fassadenpaneel-Dicke und Rasteränderung (siehe Prüfbericht). Höhen-/Neigungsänderungen bestehender Fassaden sind im aktuellen Endpunkt ausdrücklich nicht unterstützt. Die Feldmatrix bezeichnet Bindings; sie ist keine Zusicherung, dass Archicad jede Änderung an jedem Feld übernimmt.
