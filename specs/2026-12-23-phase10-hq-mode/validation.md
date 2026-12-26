# Validation — Phase 10: HQ Mode (High Quality Mode)

Datum: 2026-12-23
Branch: `feature/2026-12-23-phase10-hq-mode`

Legt fest, wie die Implementierung dieser Phase erfolgreich geprüft wird.
Referenzen: `../mission.md`, `../roadmap.md` (Phase 10 + Querschnitt),
`../tech-stack.md`, sowie `requirements.md` und `plan.md` in diesem
Verzeichnis.

## Muss-Kriterien (alle müssen erfüllt sein)

1. **Build und Tests:** Projekt kompiliert per CMake fehlerfrei; alle
   Unit-Tests (CTest) bestanden, lokal und in der CI grün auf allen drei
   Plattformen.
2. **Einstellung:** Einstellungen → Allgemein → Sektion „HQ Mode" vorhanden,
   Default aus, persistiert (QSettings `hqmode/enabled`), wird nach Neustart
   übernommen.
3. **AG1/AG3 (≤16 Bit, HQ an):** ≤16-Bit-Bild (FIT 16 Bit, PNG 8 Bit) lädt
   mit HQ an **identisch** wie mit HQ aus — Format `RGBX64`/`Grayscale16`,
   gleiche Pixelwerte, gleiche Anzeige.
4. **AG2/AG4 (>16 Bit, HQ aus):** >16-Bit-Quelle (z. B. FITS BITPIX -32/64,
   XISF float64, TIFF Float32) lädt mit HQ aus wie bisher linear auf 16 Bit —
   Regression gegen bisheriges Verhalten (gleiche Pixel wie vor Phase 10).
5. **AG5 (>16 Bit, HQ an):** >16-Bit-Quelle lädt als `Format_RGBX32FPx4`
   (RGB) bzw. repliziertes `RGBX32FPx4` (Mono); Werte in [0,1];
   `ImageIO::load` konvertiert FPx4 nicht auf 16 Bit; Anzeige zeigt das Bild
   korrekt (Display-Konvertierung auf 8 Bit); Toolbar-Badge zeigt HQ-Status
   der geladenen Datei (an bei Float-Bild, aus bei 16-Bit-Bild).
   **Kurzinfo (User-Entscheid 2026-12-24):** Bildpixel/Pixelformat zeigen
   Auflösung und Quell-Bittiefe/Datentyp der Datei — z. B. 8-Bit-JPEG →
   „…\n8 Bit Int" (intern 16 Bit), Float32-FITS mit HQ aus → „32 Bit Float".
6. **AG6 Umstellung Smart Pointer + Renames:** `m_original`, `m_current` und
   `m_Process` (`MainWindow`) sind `std::unique_ptr<ImageDocument>`
   („kein Bild“ = `nullptr`); `ImageView` nutzt `m_current`/`m_original`
   (`setOriginalImage()`/`originalImage()`); Verhalten identisch (Autostretch,
   MTF, HQ-Badge, Bildformat-Label, Clipping-Referenz); alle bestehenden Tests
   grün.
7. **AG8 Histogramm:** Histogramm eines FPx4-Bildes wird berechnet (Bins über
   [0,1], 256/65536 Bins, Mono eine Linie); 16-Bit-Histogramm unverändert.
8. **AG9 MTF:** Manuelle/iterative MTF und Autostretch liefern auf FPx4-Bildern
   plausible Float-Ergebnisse in [0,1]; auf 16-Bit-Bildern unverändert.
9. **AG10 Clipping (umgesetzt):** Clipping-Overlay wertet FPx4 relativ zu 1.0
   aus (Schwellen % wie eingestellt, intern /1.0); 16-Bit-Pfad weiterhin relativ
   zu 65535.
10. **AG11 Speichern (umgesetzt):** FPx4-Bild speichern (FITS/XISF/TIFF) schreibt Float
    verlustfrei (kein /65535); erneutes Laden der gespeicherten Datei liefert
    die gleichen Float-Werte (Roundtrip). 16-Bit-Speichern unverändert.
    **Format-/Pixelformat-Regel (User-Entscheid 2026-12-24):** „Speichern"
    schreibt exakt im Einleseformat + Pixelformat der Quelle (gleiche
    Auflösung); „Speichern unter…" erlaubt wahlfreies Dateiformat +
    Pixelformat (Default Einleseformat; Auflösung unverändert; Pixelformat-
    Auswahl bei nicht unterstützten Formaten inaktiv).
11. **AG12 Pixelwertanzeige (umgesetzt, User-Entscheid 2026-12-24):** Pixelwert unter dem
    Mauszeiger wird aus dem Dokument gelesen (volle Präzision, nicht aus dem
    8-Bit-Anzeigebild): FPx4 float [0,1] geclampt (kein /65535), 16 Bit /65535;
    Anzeige 0,000–1,000 (3 Nachkommastellen) in beiden Modi; Mono R=G=B; bei
    Autostretch/MTF Werte des angezeigten (gestreckten) Bildes.
12. **Querschnitt:** Persistierungs-, Rückfrage- und Shortcut-Regeln
    (`../roadmap.md` Querschnitt) bleiben eingehalten; HQ Mode setzt kein
    Dirty-Flag allein durch Einlesen.
