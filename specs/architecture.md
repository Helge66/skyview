# skyview — Architekturbild

Grafische Darstellung: [`architecture.svg`](architecture.svg) (Kontext +
Komponenten + Schnittstellen auf einen Blick). Darunter die gleichen Inhalte
als Mermaid/Text.

![Architekturbild](architecture.svg)

Zwei Ebenen: **Kontextbild** (externe Abhängigkeiten und Systemgrenzen) und
**Komponentenbild** (interne Module und Schnittstellen). Modularer Aufbau mit
definierten Schnittstellen zwischen **GUI, Dateizugriff, Bildmanipulationen
und Funktionen** (siehe `tech-stack.md` „Architektur"); mehrere
Programminstanzen sind möglich (Voraussetzung Synchronbetrieb, Phase 6).

## 1. Kontextbild — externe Abhängigkeiten

```mermaid
flowchart LR
    USER["User<br/>startet skyview, wählt Bilddatei"]
    DEV["Entwickler<br/>VS Code + CMake Tools + C/C++"]
    CI["GitHub Actions<br/>CI-Matrix: Linux / Windows / macOS"]

    subgraph SKYVIEW["skyview (ausführbare Datei, C++17)"]
        direction TB
        MAIN["main()<br/>CLI: --lang=de|en, Datei-Argument"]
        GUI["GUI-Schicht (Qt6 Widgets)"]
        CORE["Kern: Schnittstellen + Loader + Bildmodell"]
    end

    subgraph EXT["Externe Abhängigkeiten (Laufzeit)"]
        OS["Betriebssystem<br/>Linux / Windows / macOS"]
        QT["Qt6: QtCore · QtGui · QtWidgets<br/>moc/rcc/uic, QTranslator, QSettings, Ressourcen :/i18n"]
        CF["cfitsio (C-API, fitsio.h)<br/>FITS-Dateien lesen"]
    end

    subgraph BUILD["Externe Abhängigkeiten (nur Build/Dev)"]
        TOOL["Build-Toolchain<br/>CMake ≥ 3.19, Ninja, C++17-Compiler"]
        LING["Qt LinguistTools (lrelease)<br/>.ts → .qm (in Binary eingebettet)"]
        TD["testdata/*.fit<br/>Testbilder (nur Dev/Test)"]
    end

    USER --> SKYVIEW
    DEV --> SKYVIEW
    CI -->|"baut mit"| TOOL
    SKYVIEW --> OS
    GUI --> QT
    MAIN --> QT
    CORE --> CF
    TOOL --> SKYVIEW
    LING -->|"erzeugt"| SKYVIEW
    CORE -.->|"liest"| TD
    CI -.->|"prüft"| SKYVIEW
```

### Abhängigkeitsliste

| Abhängigkeit | Typ | Schnittstelle / Nutzung | wann |
|---|---|---|---|
| Betriebssystem (Linux/Windows/macOS) | extern, Laufzeit | POSIX-/Win32-API, Dateisystem, QSettings-INI | immer |
| Qt6 (QtCore, QtGui, QtWidgets) | extern, Laufzeit | Qt-APIs (QMainWindow, QWidget, QImage, QPainter, QFileDialog, QTranslator); Ressourcen `:/i18n/*.qm`; QSettings | immer |
| Qt6::Test | extern, nur Test | Qt-Test-Framework (QTEST_MAIN, QCOMPARE, QVERIFY) für Unit-Tests in `tests/` via CTest | Build/Test |
| cfitsio | extern, Laufzeit | C-API `fitsio.h`: `fits_open_file`, `fits_get_img_param`, `fits_read_pixll`, `fits_get_hdrspace`, `fits_read_record`, `fits_close_file` | beim FITS-Einlesen |
| CMake + Ninja + C++17-Compiler | extern, Build | `CMakeLists.txt` (`find_package(Qt6)`, `find_library(cfitsio)`, lrelease-Custom-Commands) | Build |
| Qt LinguistTools (lrelease) | extern, Build | `.ts` → `.qm`, per qrc in die Binary eingebettet | Build |
| GitHub Actions | extern, CI | `.github/workflows/build.yml` Build-Matrix | Push/PR |
| VS Code + CMake Tools + C/C++ | extern, Dev | `.vscode/tasks.json`, `launch.json` | Entwicklung |
| testdata/ | repo-intern, Test | `testdata/test-linear-rgb.fit` (Lesezugriff) | Dev/Test |

### Systemgrenzen / externe Schnittstellen der Anwendung

- **Kommandozeile:** `skyview [--lang=de|en] [Bilddatei]`; Exit-Code 0.
- **Dateisystem (lesend):** FITS-Dateien (beliebige Endung), QSettings-INI
  (`~/.config/skyview/skyview.conf` bzw. plattformüblich).
- **Ressourcen (eingebettet):** `:/i18n/skyview_de.qm`, `:/i18n/skyview_en.qm`.
- **Bildschirm/GUI:** Qt6-Plattform-Plugin (xcb/Windows/macOS).

## 2. Komponentenbild — interne Module und Schnittstellen

```mermaid
flowchart TB
    subgraph GUI["GUI — Qt6 Widgets (nativ)"]
        MW["MainWindow<br/>Menüleiste oben / Werkzeugleiste unten<br/>Datei→Öffnen (Filter *.fit *.fits / *)"]
        IV["ImageView<br/>zentraler Bildbereich, linear, Letterbox"]
        ED["ErrorDialog<br/>Klartext-Fehler mit Funktionsangabe"]
    end

    subgraph IF["Definierte interne Schnittstellen"]
        IL["«interface» IImageLoader<br/>load(path) → unique_ptr<ImageDocument><br/>wirft SkyviewError"]
        ID["ImageDocument<br/>image(), metadata(), sourcePath()<br/>isDirty()/setDirty() (aktiv ab Phase 4)"]
        SE["SkyviewError<br/>function() + message()"]
    end

    subgraph IO["Dateizugriff / Persistenz"]
        FL["FitsLoader : IImageLoader (cfitsio)<br/>Phase 1: FIT"]
        FL2["Weitere Loader : IImageLoader<br/>Phase 2+: XISF, HEIF, TIFF, JPG, PNG, BMP, ARW"]
    end

    subgraph PROC["Bildmanipulation / Funktionen"]
        ST["Stretch-Funktionen (Phase 4)<br/>setzen Dirty-Flag auf ImageDocument"]
        AN["Histogramm, Platesolve, Tilt (Phase 5)"]
    end

    SYNC["Synchronbetrieb mehrerer Instanzen (Phase 6)<br/>ViewSync / ProcSync"]

    MW --> IV
    MW -->|"nutzt nur"| IL
    IL --> FL
    IL -.-> FL2
    FL -->|"erzeugt"| ID
    FL -.->|"wirft"| SE
    ED -->|"zeigt"| SE
    MW --> ED
    IV -->|"zeigt"| ID
    ID --> ST
    ST -->|"setDirty(true)"| ID
    ID --> AN
    MW --> SYNC
```

### Interne Schnittstellen im Detail

| Schnittstelle | Datei | Vertrag |
|---|---|---|
| `IImageLoader` | `src/IImageLoader.h` | `load(path)` liefert `ImageDocument` inkl. Metadaten; Fehler als `SkyviewError` mit Funktionsname. GUI kennt nur diese Schnittstelle. |
| `ImageDocument` | `src/ImageDocument.h` | Bild (`QImage`) + Metadaten (FITS-Header) + Quellpfad; Dirty-Flag-Schnittstelle `isDirty()/setDirty()` (Manipulations-Tracking, aktiv ab Phase 4). |
| `SkyviewError` | `src/SkyviewError.h` | Fehler mit `function()` (fehlerliefernde Funktion) + `message()`; wird von `ErrorDialog` als Klartext-Dialog angezeigt. |
| `FitsLoader` | `src/FitsLoader.*` | Konkrete `IImageLoader`-Implementierung auf cfitsio (FIT, Graustufen/RGB, ROWORDER). |
| `MainWindow::openFile` | `src/MainWindow.*` | Verbindet GUI mit Loader; fängt `SkyviewError` ab → `ErrorDialog`. |

## 3. Modulzuordnung (aktueller Stand)

| Modul | Datei(en) | Phase |
|---|---|---|
| Einstieg, CLI, i18n-Setup | `src/main.cpp`, `translations/*.ts` | 1 |
| Hauptfenster, Menü, Werkzeugleiste, Dateidialog | `src/MainWindow.*` | 1 (Grundgerüst) |
| Bildanzeigebereich | `src/ImageView.*` | 1 |
| Fehlerdialog (Querschnitt) | `src/ErrorDialog.*`, `src/SkyviewError.h` | 1 |
| Schnittstelle Dateizugriff | `src/IImageLoader.h` | 1 |
| Bildmodell inkl. Dirty-Flag | `src/ImageDocument.h` | 1 (aktiv ab Phase 4) |
| FITS-Loader/Writer (cfitsio) | `src/FitsLoader.*`, `src/FitsWriter.*` | 1 / 2 |
| Format-Dispatcher (Erkennung per Magic/Endung) | `src/ImageIO.*` | 2 |
| Loader/Writer JPG/PNG/BMP (Qt `QImage`) | `src/QtImageLoader.*`, `src/QtImageWriter.*` | 2 |
| Loader/Writer TIFF (libtiff) | `src/TiffLoader.*`, `src/TiffWriter.*` | 2 |
| Loader/Writer HEIF (libheif, HEVC/x265) | `src/HeifLoader.*`, `src/HeifWriter.*` | 2 |
| Loader ARW (libraw) / Writer ARW (TIFF-Container, best effort) | `src/ArwLoader.*`, `src/ArwWriter.*` | 2 |
| Loader/Writer XISF (eigener Parser/Serializer) | `src/XisfLoader.*`, `src/XisfWriter.*` | 2 |
| Schnittstelle Speichern | `src/IImageWriter.h` | 2 |
| Unit-Tests (Qt Test, CTest) | `tests/tst_*.cpp` | ab Phase 1 (Querschnitt) |
| Stretch-Funktionen, Sättigung | manipulieren `ImageDocument`, setzen Dirty-Flag | 4 |
| Histogramm, Platesolve, Tilt | Analyse-Overlays auf `ImageDocument` | 5 |
| Synchronbetrieb (ViewSync/ProcSync) | mehrere Instanzen | 6 |

## 4. Grundsätze

- Die **GUI hängt nur an den internen Schnittstellen** (`IImageLoader`,
  `ImageDocument`, `SkyviewError`), nie an konkreten Formaten oder externen
  Bibliotheken außer Qt6.
- **Externe Laufzeitabhängigkeiten** sind bewusst schlank: Qt6 (GUI) und
  cfitsio (FITS) — beide Standardbibliotheken (tech-stack.md „Leitregel").
- **Build-Abhängigkeiten** (CMake, Ninja, Compiler, lrelease, CI, VS Code)
  berühren nie den Laufzeitcode.
- **Dateizugriff** erfolgt ausschließlich über `IImageLoader::load`; neue
  Formate erweitern die Schnittstelle, nicht die GUI.
- **Manipulationen** arbeiten auf dem temporären `ImageDocument` und melden
  sich über das Dirty-Flag; erst explizites Speichern wird destruktiv
  (mission.md Kernprinzip 1).
- **Mehrere Instanzen** sind von Beginn an möglich (tech-stack.md); die
  Synchronisation (Phase 6) koppelt sie lose über die GUI-Schicht.
