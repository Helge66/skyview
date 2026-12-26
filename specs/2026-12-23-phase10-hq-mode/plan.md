# Plan — Phase 10: HQ Mode (High Quality Mode)

Datum: 2026-12-23
Branch: `feature/2026-12-23-phase10-hq-mode`

Aufgabengruppen in Umsetzungsreihenfolge. Referenzen: `../mission.md`,
`../roadmap.md` (Phase 10 + Querschnitt), `../tech-stack.md` (Architektur,
GUI, Shortcuts, Versionierung), sowie `requirements.md` und
`validation.md` in diesem Verzeichnis. Baut auf Phase 9 auf
(`../2026-12-19-phase9-menu-wiring/`).

## Voraussetzung

Phase 9 ist abgeschlossen (Release 0.9.0): 16-Bit-Pipeline — alle Bilder
werden als `QImage::Format_RGBX64` (RGB) bzw. `Format_Grayscale16` (Mono)
geführt (`ImageIO::load` konvertiert, `src/ImageIO.cpp`); FITS/XISF/TIFF
skalieren >16-Bit-Quellen linear auf 16 Bit.

## AG1 — Lesen ≤ 16 Bit, HQ Mode an

- Einstellung **Einstellungen → Allgemein → Sektion „HQ Mode"** anlegen
  (an/aus, Default **aus**, persistiert via QSettings `hqmode/enabled`;
  User-Entscheid 2026-12-23).
- Loader-Verhalten für Quellen ≤ 16 Bit (Ganzzahl) **unverändert**: immer
  16-Bit-Pipeline, unabhängig vom HQ Mode.
- Test: ≤16-Bit-Bild (FIT 16 Bit, PNG 8 Bit) mit HQ an und aus laden —
  identisches Ergebnis (`Format_RGBX64`/`Format_Grayscale16`, gleiche Pixel).

## AG2 — Lesen > 16 Bit, HQ Mode aus

- Regression: Quellen > 16 Bit (FITS BITPIX 32/64/-32/-64, XISF uint32/float64,
  TIFF 32/64-Bit/Float) mit HQ **aus** laden — Verhalten wie bisher: linear auf
  16 Bit skaliert (kein min-max-Crush), identische Pixel wie ohne HQ Mode.

## AG3 — Lesen + Anzeigen ≤ 16 Bit, HQ Mode an

- Anzeige-Pfad für 16-Bit-Bilder unverändert (`ImageView` arbeitet mit
  `RGBX64`/`Grayscale16`); HQ an ändert nichts an der Darstellung.

## AG4 — Lesen + Anzeigen > 16 Bit, HQ Mode aus

- End-to-End wie bisher: >16-Bit-Quelle mit HQ aus → 16-Bit-Anzeige.

## AG5 — Lesen + Anzeigen > 16 Bit, HQ Mode an (Float-Pfad)

- Loader liefern bei >16-Bit-Quellen + HQ an **Float**: RGB →
  `QImage::Format_RGBX32FPx4`, Mono → `Format_RGBX32FPx4` mit repliziertem
  Kanal (Qt hat kein Grayscale-Float-Format — User-Entscheid 2026-12-23).
- `ImageIO::load` konvertiert `Format_RGBX32FPx4` **nicht** mehr auf 16 Bit.
- Float-Werte normiert auf **[0,1]** (wie bisheriges clamp01 bei FITS-Float).
- Anzeige: `ImageView` mappt FPx4 nur für die Darstellung auf 8 Bit
  (Display-Konvertierung, Bilddaten bleiben Float).
- **Toolbar-Status-Badge:** aktiver HQ-Status der eingelesenen Datei anzeigen
  (z. B. Label „HQ" hervorgehoben, wenn `document()->image().format()` ein
  FPx4-Format ist; sonst dezenter/inaktiv). Einstellung selbst nur im Menü
  (User-Entscheid 2026-12-23).
- **Toolbar-Bildformat-Anzeige:** unterhalb des HQ-Status-Badges ein Label
  mit Bildpunkteauflösung und Format des Bildpunktes des **eingelesenen Bildes**
  (Quell-Bittiefe + Datentyp, nicht die interne Pipeline) anzeigen — z. B.
  „6224x4168\n8 Bit Int" für ein 8-Bit-JPEG (intern 16 Bit verarbeitet),
  „3344x2239\n32 Bit Float" für ein Float32-FITS (auch mit HQ aus). Die Loader
  hinterlegen die Quell-Bittiefe/-Typ in den Metadaten (`sourceBitDepth`,
  `sourceDataType`); `updateImageFormatLabel()` liest sie aus `m_original` —
  unabhängig vom HQ-Mode-Status und unabhängig von der HQ-Mode-Konfiguration.
  (User-Entscheid 2026-12-24; zweizeilig, Bittiefe als „Bit" ausgeschrieben;
  früher: Anzeige des internen `QImage::Format`.)

## AG6 — Umstellung auf Smart Pointer (ImageDocument) + Renames

**User-Entscheid 2026-12-24 (umgesetzt):** Die QImage-Member von `MainWindow`
werden auf Smart Pointer vom Typ `ImageDocument` umgestellt und umbenannt:

- `QImage m_pristine` → `std::unique_ptr<ImageDocument> m_original`
  (unverändertes Ladeergebnis; „kein Bild“ = `nullptr` statt `isNull()`)
- `std::unique_ptr<ImageDocument> m_document` → `m_current`
  (aktuell geladenes/bearbeitetes Bild; öffentlicher Accessor `document()` bleibt)
- `QImage m_stretchBase` → `std::unique_ptr<ImageDocument> m_Process`
  (kumulatives Arbeitsbild der MTF-Sitzung; zukünftig für alle temporären
  Manipulationen vorgesehen)
- Alle drei Member sind `std::unique_ptr<ImageDocument>`; `m_original` und
  `m_Process` werden beim Laden bzw. beim Öffnen der MTF-Sitzung als Kopie
  des `ImageDocument` (Bild + Metadaten + Quellpfad + Format) angelegt.
- Renames gelten auch in `ImageView` (`m_document` → `m_current`,
  `m_pristine` → `m_original`, `setPristineImage()` → `setOriginalImage()`,
  `pristineImage()` → `originalImage()`) sowie in betroffenen Tests.
- Alle Verwendungen in `MainWindow.cpp` angepasst
  (`m_pristine.isNull()` → `!m_original`, `m_pristine.format()` →
  `m_original->image().format()`, `m_view->setOriginalImage(m_original->image())`,
  `m_stretchBase = MtfStretch::applyToImage(...)` →
  `m_Process->setImage(MtfStretch::applyToImage(m_Process->image(), ...))` usw.)
- Verhalten muss identisch bleiben: Autostretch arbeitet weiter auf
  `m_original`, MTF-Sitzung kumuliert auf `m_Process`, HQ-Badge und
  Bildformat-Label lesen aus `m_original->image()`. Reiner Retype + Rename —
  der Datenfluss ändert sich nicht (Autostretch schreibt weiter in
  `m_current->setImage(...)`).
- Tests: bestehende Tests müssen nach der Umstellung unverändert grün bleiben.

## AG8 — Histogramm HQ an/aus (umgesetzt)

- `Histogram::computeAll/computeAll16` für `Format_RGBX32FPx4` erweitern:
  Bins über [0,1] (256 bzw. 65536 Bins wie bisher), Mono repliziert → eine
  Linie wie bei Grayscale. Umsetzung: Float-Pfad in `compute`/`computeAll`/
  `compute16`/`computeAll16` (Bin = floor(v × Bins), geclampt; v ∈ [0,1] wird
  geclampt), dazu `Histogram::isReplicatedMono()` für repliziertes Mono.
- `MainWindow::updateHistogramBar` erkennt FPx4 und übergibt Float-Pfad
  (umgesetzt: `isReplicatedMono` → eine Linie wie bei Grayscale; sonst
  Kanalmaske wie gehabt, Histogramm rechnet FPx4 direkt).
- 16-Bit-Pfad unverändert (Regressionstests grün).

## AG9 — nMTF-Histogrammtransformatio HQ an/aus (umgesetzt)

- `MtfStretch::applyToImage` für FPx4: Float-Pfad in [0,1] (statt quint16/65535);
  `estimateAuto`/`estimateAutoLinked` mit Float-Perzentilen. Umsetzung: FPx4
  bleibt FPx4 (Float verlustfrei), MTF rechnet in [0,1] mit clamp01;
  Autostretch-Histogramme über Float-Bins (floor(v×65536), geclampt).
- Autostretch und manueller/iterativer Stretch funktionieren in beiden Modi
  (Tests: FPx4-Stretch in [0,1], Kanalmaske, Float-Perzentilen; 16-Bit-Pfad
  unverändert, Regressionstests grün).

## AG10 — Clipping HQ an/aus (umgesetzt)

- `ImageView::applyClipping` für FPx4: Schwellen als Anteil von **1.0**
  statt 65535 (Prozentwerte aus den Einstellungen bleiben %, intern /1.0).
  Umsetzung: eigener FPx4-Zweig (Float-Schwellen direkt gegen `blackFrac`/
  `whiteFrac`, Ausgabe RGBX64); `paintEvent` übergibt bei FPx4 + RGB-Ansicht
  das Float-Original (volle Präzision), nicht das 8-Bit-Anzeigebild.
- 16-Bit-Pfad unverändert (weiterhin /65535) — Regressionstest grün.

## AG11 — Speichern im HQ Mode (verlustfrei + Format-/Pixelformat-Wahl) (umgesetzt)

**User-Entscheid 2026-12-24 (Spec-Ergänzung, mission.md Kernprinzip 5):**
- **Verlustfrei:** Writer erkennen `Format_RGBX32FPx4` und schreiben Float
  verlustfrei: FITS BITPIX -32 ohne /65535, XISF float, TIFF Float32 — sonst
  ginge die HQ-Präzision beim Speichern verloren (User-Entscheid 2026-12-23).
  `ImageIO::save` reicht das FPx4-Bild unverändert an die Writer durch.
- **„Speichern"** schreibt exakt im **Einleseformat und Pixelformat der
  Quelldatei** (gleiche Auflösung) — z. B. Float32-FITS bleibt Float32-Datei,
  auch wenn mit HQ aus intern 16 Bit vorlag (Rückkonvertierung beim Schreiben).
- **„Speichern unter…"**: Dateiformat wahlfrei (fit, tiff, xisf, heif, jpg, png,
  bmp, arw); Auflösung und Bildinhalt unverändert (kein Resampling).
  Zusätzlich wählbares **Pixelformat**, soweit das Format es unterstützt
  (z. B. FITS 8/16/32/64 Int + 32/64 Float, TIFF 8/16/32 Int + 32 Float,
  PNG 8/16 Int). **Default = Einleseformat und Einlese-Pixelformat** des Bildes.
  Ist für das gewählte Dateiformat keine Pixelformat-Wahl möglich (JPEG/BMP/
  HEIF/ARW nur 8 Bit), ist die Pixelformat-Auswahl **inaktiv**.
- Umsetzung: `PixelFormat`-Enum (`IImageWriter.h`), `ImageIO::save(doc, path, pf)`
  mit `supportedPixelFormats()`/`sourcePixelFormat()` (Metadaten `sourceBitDepth`/
  `sourceDataType`, Fallback FITS-BITPIX); FITS-Writer schreibt BITPIX 8/16/32
  (unsigned + BZERO) bzw. -32/-64, FPx4 verlustfrei ohne /65535; TIFFWriter
  (8/16/32 UINT, 32 IEEEFP), XisfWriter (UInt8/16/32, Float32/64); Qt/HEIF/ARW
  ignorieren pf (8 Bit). „Speichern unter…“: Pixelfomat-Dialog nur wenn das
  Zielformat >1 Pixelformat erlaubt, Default = Einlese-Pixelformat.
- 16-Bit-Speichern unverändert.

## AG12 — Pixelwertanzeige im HQ Mode (umgesetzt)

**User-Entscheid 2026-12-24:** Die Pixelwertanzeige (Werkzeugleiste, Phase 7)
braucht durch den HQ Mode **keine Verhaltensänderung**, das wird hier festgeschrieben:

- Wertequelle bleibt das **aktuell angezeigte Dokument** (`m_current`), nicht das
  auf 8 Bit gewandelte Anzeige-Zwischenbild — volle Präzision in beiden Modi.
- FPx4 (HQ an): Float-Wert liegt bereits normiert in [0,1] vor, wird geclampt,
  **kein /65535**; 16-Bit-Pipeline unverändert (/65535). Skala identisch [0,1].
- Anzeigeformat unverändert: relativ 0,000–1,000 mit **3 Nachkommastellen** in
  beiden Modi (User-Entscheid 2026-12-24: 3 Stellen beibehalten).
- Mono (FPx4 mit repliziertem Kanal): R=G=B=Mono-Wert wie bei Grayscale.
- Bei aktivem Autostretch/MTF zeigt die Anzeige die Werte des gestreckten
  Bildes (Status quo Phase 7, User-Entscheid 2026-12-24).
- Umsetzung/Test: `ImageView::pixelValueAt` liest FPx4 float direkt [0,1]
  (geclampt, kein /65535); Test `pixelValueAtFpx4ReadsDocumentFloat` (FPx4-Werte,
  Mono R=G=B, 16-Bit-Regression /65535) grün.

## AG13 — Tests und Doku (abgeschlossen)

- Unit-Tests: CTest 8/8 grün (inkl. neuer FPx4-Tests für AG8–AG12).
- `CLASS-DIAGRAM.md` aktualisiert (m_current/m_original/m_Process, PixelFormat,
  load/save mit hqMode/PixelFormat); `README.md` Kurzanleitung um HQ Mode +
  Speichern-Regeln ergänzt; `CHANGELOG.md` um Phase-10-Eintrag ergänzt.
- Release 0.9.0 gemäß `../tech-stack.md` Versionierung (Phasen 10–17 bündeln,
  User-Entscheid 2026-12-16) — Version bleibt 0.9.0.
