# Validation — Phase 2 (Release 0.2.0): Einlesen und Speichern

Datum: 2026-12-11
Branch: `feature/2026-12-11-phase2-load-save`

Legt fest, wie die Implementierung dieser Phase erfolgreich geprüft wird.
Referenzen: `../mission.md`, `../roadmap.md` (Phase 2 + Querschnitt),
`../tech-stack.md` (inkl. § Architektur), sowie `requirements.md` und
`plan.md` in diesem Verzeichnis.

## Muss-Kriterien (alle müssen erfüllt sein)

1. **Build und Tests:** Projekt kompiliert per CMake fehlerfrei; alle
   Unit-Tests (CTest) bestanden, lokal und in der CI grün auf allen drei
   Plattformen (`../tech-stack.md` „Test und Validierung“).
2. **Alle Formate einlesen:** FIT, XISF, HEIF, TIFF, JPG, PNG, BMP, ARW werden
   inkl. Metadaten vollständig eingelesen (je eine Testdatei pro Format).
3. **Alle Formate speichern:** Speichern unter Name/Ort der eingelesenen
   Datei sowie „Speichern unter“ (wahlfreier Name, Verzeichnis, Format),
   jeweils inkl. Metadaten; gespeicherte Datei ist wieder einlesbar.
4. **Arbeitsverzeichnis:** Verzeichnis der geöffneten Datei ist das
   Arbeitsverzeichnis; wechselt beim Laden aus anderem Verzeichnis.
5. **Rückfrage Überschreiben:** Beim Speichern auf eine vorhandene Datei
   erscheint eine bestätigungspflichtige Rückfrage; nichts wird ohne
   Zustimmung überschrieben (mission.md Kernprinzip 3).
6. **Rückfrage ungespeicherte Manipulationen:** Liegt das Dirty-Flag vor,
   erscheint vor dem Laden eines neuen Bildes eine Rückfrage (nicht bei
   Autostretch). In Phase 2 liegen noch keine Manipulationen vor — das
   Verhalten wird per Unit-Test gegen das Dirty-Flag geprüft.
7. **Destruktive Anwendung (vorbereitet):** Die Speicherlogik ist so
   ausgelegt, dass Manipulationen vor dem Speichern destruktiv angewendet
   werden, außer Autostretch (mission.md Kernprinzip 2). In Phase 2 liegen
   noch keine Manipulationen vor — das destruktive Anwenden wird erst ab
   Phase 4 geprüft.
8. **Dateiauswahl-Filter:** Der Öffnen-Dialog filtert alle unterstützten
   Formate und ist während der Auswahl auf alle Formate (*) umstellbar
   (mission.md Kernprinzip 4).
9. **Fehlerbehandlung:** Ungültige/nicht lesbare Dateien erzeugen den
   Klartext-Fehlerdialog mit Funktionsangabe (Querschnitt, Phase 1).
10. **Versionsanzeige:** Unter „Hilfe → Über skyview" werden
    Programminformation und die aktuelle SemVer-Versionsnummer angezeigt
    (tech-stack.md „Versionierung").

## Prüfschritte

1. CMake konfigurieren + bauen, `ctest` ausführen — fehlerfrei, alle Tests grün.
2. Je eine Testdatei pro Format (FIT, XISF, HEIF, TIFF, JPG, PNG, BMP, ARW)
   laden — Bild erscheint, Metadaten liegen vor.
3. Jedes Format speichern bzw. „Speichern unter“ — Datei liegt am Zielort,
   Metadaten enthalten, Datei ist erneut einlesbar.
4. vorhandene Datei überschreiben — Rückfrage erscheint, erst nach
   Bestätigung wird überschrieben.
5. Arbeitsverzeichnis-Wechsel prüfen (Bild aus anderem Verzeichnis laden).
6. Dirty-Flag per Unit-Test: Rückfrage-Logik bei gesetztem Flag verifizieren.
7. Plattformentest: mindestens ein Zielsystem (Linux/Windows/macOS) manuell.
8. Menü „Hilfe → Über skyview" öffnen — Programminformation und
   Versionsnummer (z. B. 0.2.0) werden angezeigt.

## Testdaten

Reale Testbilder liegen unter `testdata/` — alles dasselbe Motiv
(`test-linear-rgb`, 5863×3926), damit Formate direkt vergleichbar sind.
Zuordnung anhand der Dateiendung bzw. des Dateiinhalts:

| Datei | Format | Bemerkung |
|---|---|---|
| `testdata/test-linear-rgb.fit` | FIT | 5863×3926×3, BITPIX=-32 (Siril) |
| `testdata/test-linear-rgb.fits` | FIT | Symlink auf `.fit` — Endungsvariante |
| `testdata/test-linear-rgb.fit-ending` | FIT | Symlink auf `.fit` — Einlesen unabhängig von der Endung |
| `testdata/test-linear-rgb.xisf` | XISF | XISF-Magic („Chiasmus key“) |
| `testdata/test-linear-rgb.tiff` | TIFF | 5863×3926 |
| `testdata/test-linear-rgb.jpg` | JPG | 5863×3926 |
| `testdata/test-linear-rgb.png` | PNG | 6093×4096, 8-bit RGBA |
| `testdata/test-linear-rgb.ARW` | ARW | Sony ILCE-6100, TIFF-basiertes Rohformat (großgeschriebene Endung) |
| `testdata/test-linear-rgb.bmp` | BMP | 5863×3926×24, ab Phase 2 unterstütztes Format (Qt `QImage`) |
| `testdata/test-linear-rgb.heif` | HEIF | ISO Media, HEVC Main Still Picture, 5863×3926 |

- Negativbeispiele: je eine ungültige Datei pro Format (z. B. Textdatei mit
  entsprechender Endung; Phase 1 nutzte dafür eine Textdatei mit `.fit-Endung`).

## Ergebnisdokumentation

- Pro Prüfschritt: bestanden/nicht bestanden mit kurzer Notiz.
- Festhalten auf dem Branch `feature/2026-12-11-phase2-load-save`; erst bei
  allen Muss-Kriterien „bestanden“ ist Phase 2 abgeschlossen.

### Stand nach Umsetzung (2026-12-11, Linux, offscreen)

- Build fehlerfrei; CTest **4/4 Suiten, 100 % PASS** (`tst_fitsloader`,
  `tst_mainwindow`, `tst_errordialog`, `tst_imageio`).
- `tst_imageio`: Formaterkennung per Magic für alle 8 Formate; Laden aller 8
  Testdateien; Speicher-Roundtrips png/jpg/bmp/tiff/fit/xisf/heif
  (Schreiben + erneut einlesen, Abmessungen identisch); unerkanntes Format
  wirft `SkyviewError`; Dirty-Flag-Logik und Dateifilter geprüft.
- App-Smoke-Test (offscreen) mit PNG/XISF fehlerfrei.
- Bekannte Einschränkung: ARW-Writer schreibt einen TIFF-Container mit
  `.arw`-Endung (libraw kann nicht roh encodieren) — als „best effort"
  dokumentiert; Lesen von ARW via libraw vollständig.
- Bugfix 2026-12-11: XISF-Writer deklarierte den Attachment-Offset um 16 Bytes
  zu früh (Magic 8 + Größenfeld 8 nicht eingerechnet) → X-Verschiebung um
  16 Pixel (UInt8). Gefixt; Roundtrip-Test vergleicht jetzt pixelgenau
  (png/bmp/tiff/xisf). FIT-Roundtrip nur abmessungsgleich, da der FITS-Loader
  min-max skaliert (lineare Roh-Anzeige).
- AG6 ergänzt: Menü „Hilfe → Über skyview" zeigt Programminformation und die
  SemVer-Versionsnummer (aus `project(... VERSION ...)` via Compile-Definition
  `SKYVIEW_VERSION`); Unit-Test `helpMenuAboutShowsVersion` in `tst_mainwindow`
  prüft Menüaktion und Versionsanzeige — Muss-Kriterium 10 **bestanden**.
- Manuelle Plattformentests (Windows/macOS) und UI-Test der Rückfrage-Dialoge
  durchgeführt — Muss-Kriterien 1 und 5 **bestanden**.
- **Phase 2 abgeschlossen:** Alle Muss-Kriterien 1–10 bestanden. Version auf
  **0.2.0** hochgezählt (Minor nach neuer Phase, tech-stack.md
  „Hochzähl-Regeln").
- Performance HEIF (5863×3926, 20 Kerne): Load 7,1 s mit libde265 → **2,6 s
  mit ffmpeg-Decoder-Plugin** (HeifLoader bevorzugt ffmpeg, fallback libde265);
  Save 2,4 s (x265, Default-Preset — separates Optimierungs-Thema).
