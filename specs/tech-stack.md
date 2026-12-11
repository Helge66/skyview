# skyview — Tech Stack

## Leitregel

Der Stack soll so schlank wie möglich sein: nach Möglichkeit
Standardbibliotheken, plattformübergreifend, leicht zu starten und zu bauen.

## Sprache und Build

- **C/C++** als Umsetzungssprache.
- Start und Debuggen direkt aus **VS Code**.
- Auslieferung als **ausführbare Datei**.
- Plattformübergreifend kompilierbar: **Linux, Windows und macOS**.

## Test und Validierung

- **Unit-Tests** werden zur Validierung eingesetzt. Framework: **Qt Test**
  (`Qt6::Test`) — Standardbibliothek der Qt6-Installation, passt zur
  Leitregel (schlanker Stack, keine Zusatzabhängigkeit).
- Ablage der Tests in `tests/`; Build und Ausführung über **CMake/CTest**
  (`enable_testing()` + `add_test`) — lokal sowie in der CI (GitHub Actions)
  auf allen drei Plattformen zusätzlich zum Build.
- Der CI-Workflow führt die Unit-Tests bei jedem Push/PR aus; rot = Build
  fehlgeschlagen.
- GUI-nahe Aspekte (Fenstergröße, Dialoge, Anzeige) werden soweit
  automatisiert testbar geprüft; die manuelle Endprüfung pro Phase bleibt
  über die jeweilige `validation.md` dokumentiert.

## Grafische Oberfläche

- **Native integrierte GUI** — kein Web-Service.
- Nach Möglichkeit **Standardbibliotheken** verwenden.
- UI-Sprachen: **Deutsch (Default)** und **Englisch**.
- Alle Dialogfenster werden in der gewählten UI-Sprache ausgegeben —
  einschließlich **Text, Buttons und Fehlermeldungen**. Auch die
  Qt-Standard-Buttons (OK, Abbrechen, Ja, Nein …) werden über die
  Qt-eigenen Übersetzungen (`qtbase_de.qm` / `qtbase_en.qm`) lokalisiert,
  nicht hartkodiert.

## Architektur

- **Modular und übersichtlich** aufgebaut.
- Definierte Schnittstellen für den Datenaustausch zwischen **GUI,
  Dateizugriff, Bildmanipulationen und Funktionen**.
- Mehrere Programminstanzen sind möglich (Voraussetzung für den
  Synchronbetrieb).

## Datenformate und Persistenz

- Einlesen und Speichern von **FIT, XISF, HEIF, TIFF, JPG, PNG, BMP, ARW**.
- Bildformat-Bibliotheken (Systempakete, plattformübergreifend): **cfitsio**
  (FIT), **libtiff** (TIFF), **libheif** (HEIF), **libraw** (ARW); JPG/PNG/BMP
  über Qt `QImage`; XISF mit eigenem Parser/Writer (offenes Format).
- Bilddaten und **Metadaten** werden gemeinsam gespeichert.
- Bei der Auswahl einer Bilddatei wird ein Filter der möglichen Bildformate
  (Extension) verwendet; während der Auswahl ist auf alle Formate (*)
  umstellbar.

## Versionierung und Repository

- Versionierung nach **SemVer**: Hauptversionsnummer.Nebenversionsnummer.Korrekturversionsnummer.
- Langfristige Verwaltung auf **GitHub**, Projektstruktur entsprechend vorbereitet.

## Rahmenbedingungen

- Standardmonitore **12–50 Zoll**.
- Auflösungen **Full HD, WQHD, 4K UHD, 8K UHD**.
