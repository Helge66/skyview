# Requirements — Phase 10: HQ Mode (High Quality Mode)

Datum: 2026-12-23
Branch: `feature/2026-12-23-phase10-hq-mode`

## Scope

Umsetzung der **Phase 10** aus `../roadmap.md`: HQ Mode — Bilddaten mit mehr
als 16 Bit Auflösung (Ganzzahl 32/64 oder Float 32/64) verlustfrei als Float
(`QImage::Format_RGBX32FPx4`) einlesen, anzeigen, bearbeiten und speichern,
wenn HQ Mode an ist. ≤16-Bit-Quellen bleiben unabhängig vom HQ Mode in der
bisherigen 16-Bit-Pipeline.

Referenzen: `../mission.md` (Kernprinzipien), `../roadmap.md` (Phase 10 +
Querschnitt), `../tech-stack.md` (Architektur, 16-Bit-Pipeline, Versionierung),
sowie `plan.md` und `validation.md` in diesem Verzeichnis.

## Kontext

- Phasen 1–9 sind abgeschlossen (Releases 0.1.0–0.9.0). Die Pipeline ist
  durchgängig 16 Bit: `ImageIO::load` konvertiert alles auf `Format_RGBX64` /
  `Format_Grayscale16`; FITS liest zwar float, skaliert aber auf 16 Bit
  (`FitsLoader::toWord`), XISF ebenso.
- Qt 6.10: `Format_RGBX32FPx4`/`Format_RGBA32FPx4` verfügbar; es gibt **kein**
  Grayscale-Float-Format.

## Anforderungen (User-Entscheid 2026-12-23)

1. **Einstellung:** Einstellungen → Allgemein → Sektion „HQ Mode" (an/aus,
   Default **aus**, QSettings-persistiert `hqmode/enabled`).
2. **Einlesen ≤ 16 Bit:** immer 16-Bit-Pipeline, egal ob HQ an oder aus.
3. **Einlesen > 16 Bit, HQ aus:** wie bisher linear auf 16 Bit skaliert.
4. **Einlesen > 16 Bit, HQ an:** Float-Pfad — RGB als `Format_RGBX32FPx4`;
   Mono als `Format_RGBX32FPx4` mit repliziertem Kanal. Formate: FITS, XISF,
   TIFF (alle >16-Bit-Typen: Int 32/64, Float 32/64).
5. **Wertebereich Float:** normiert auf [0,1]; Histogramm-Bins und
   Clipping-Schwellen beziehen sich auf 1.0 statt 65535.
6. **Toolbar:** Status-Badge mit dem aktiven HQ-Status der eingelesenen Datei
   (Float-Bild = HQ aktiv) rechts direkt neben dem Werkzeugmenü-Button
   (Grid-Layout der Werkzeugleiste, User-Entscheid 2026-12-24, siehe
   Querschnitt in `../roadmap.md`). Anzeige-Kurzinfo als vertikaler Stapel,
   von oben nach unten: **HQ-Badge, Bildpixel (Auflösung), Pixelformat** —
   Bildpixel und Pixelformat untereinander, Bittiefe als „Bit" ausgeschrieben
   (z. B. „16 Bit Int", „32 Bit Float"; User-Entscheid 2026-12-24).
   **Pixelformat = Quell-Bittiefe/Datentyp der eingelesenen Datei**
   (User-Entscheid 2026-12-24): Auflösung und Pixelformat zeigen die
   Eigenschaften der Quelle (Loader-Metadaten `sourceBitDepth`/`sourceDataType`),
   auch wenn intern mit 16 Bit verarbeitet wird (8-Bit-JPEG → „8 Bit Int").
   Die Einstellung selbst nur im Menü.
7. **Bearbeitung:** Histogramm (AG8), MTF-Stretch/Autostretch (AG9) und
   Clipping (AG10) funktionieren in beiden Modi (16 Bit und Float).
8. **Speichern:** Writer schreiben FPx4 verlustfrei als Float zurück
   (FITS BITPIX -32 ohne /65535, XISF float, TIFF Float32).
   **„Speichern"** schreibt exakt im Einleseformat und Pixelformat der
   Quelldatei (gleiche Auflösung; User-Entscheid 2026-12-24). **„Speichern
   unter…"** ist wahlfrei in allen unterstützten Dateiformaten möglich
   (fit, tiff, xisf, heif, jpg, png, bmp, arw) mit wählbarem Pixelformat,
   soweit das Format es unterstützt; Auflösung/Bildinhalt unverändert (kein
   Resampling); Default = Einleseformat/-pixelformat; bei nicht möglicher
   Pixelformat-Wahl (z. B. JPEG nur 8 Bit) ist die Auswahl inaktiv
   (User-Entscheid 2026-12-24, siehe mission.md Kernprinzip 5).
10. **Pixelwertanzeige im HQ Mode (AG12, User-Entscheid 2026-12-24):** Die
    Werkzeugleisten-Pixelanzeige liest weiterhin das aktuell angezeigte Dokument
    in voller Präzision (nicht das 8-Bit-Anzeigebild); FPx4 float [0,1] direkt
    (kein /65535), 16 Bit /65535; Anzeige 0,000–1,000 mit 3 Nachkommastellen
    in beiden Modi; Mono repliziert R=G=B.
9. **Staging:** Umsetzung in AG1–AG12 gemäß `plan.md`; jede AG einzeln testbar.
   **AG6 (User-Entscheid 2026-12-24, umgesetzt):** `MainWindow::m_pristine`
   und `MainWindow::m_stretchBase` werden von `QImage` auf
   `std::unique_ptr<ImageDocument>` umgestellt und umbenannt
   (`m_pristine` → `m_original`, `m_document` → `m_current`,
   `m_stretchBase` → `m_Process`; Renames inkl. `ImageView` und Tests);
   Verhalten bleibt identisch (kein Bild = `nullptr`), bestehende Tests
   bleiben grün.
