# Changelog

## 2027-01-02 (Phase 17 — MCP stdio headless, 0.17.7)

- **Umgesetzt:** `skyview --mcp` startet headless — in `main.cpp` wird vor dem
  `QApplication` bei explizitem `--mcp` `qputenv("QT_QPA_PLATFORM", "offscreen")`
  gesetzt. Der MCP-Client-Subprozess (z. B. Mistral Desktop) läuft damit ohne
  DISPLAY/Wayland-Session; ohne diese Maßnahme abort des Qt-xcb-Plugins in
  `QGuiApplicationPrivate::createEventDispatcher` (qFatal, SIGABRT, Coredump).
  Nur das CLI-Flag schaltet um; GUI-Start (auch mit MCP-Checkbox an) bleibt
  unberührt.
- **Doku:** `manual.md` (Abschnitt „MCP-Zugang für eine KI": stdio headless
  ab 0.17.7 + Endpunkt-Tabelle stdio vs. HTTP), `specs/mission.md` Kernprinzip 13,
  Phase-16-Spec (`requirements.md` Transport, `validation.md` Kriterium 6).
  **Verifiziert:** `initialize` über stdin ohne DISPLAY antwortet
  `"serverInfo":{"name":"skyview","version":"0.17.7"}`; ohne `--mcp` und ohne
  DISPLAY unverändertes Verhalten (SIGABRT wie zuvor).

## 2027-01-01 (Phase 17 AG11 — Root-Wahl: nur Root-Button / Menü Datei → Öffnen / CLI-Argument, User-Entscheid 2027-01-01, 0.17.4)

- **Umgesetzt:** Klick auf eine Datei im **Bilddateifenster**, Bildwechsel
  **`<`/`>`**, Debayer-Neuladen und **MCP-`skyview_open_image`** setzen das
  Root-Verzeichnis nicht mehr und persistieren `dirguard/lastRoot` nicht
  (`openFile(…, setRoot=false)`). Root = Arbeitsverzeichnis = Dateiverzeichnis
  (inkl. Persistierung von `lastRoot`) nur noch bei **Menü Datei → Öffnen** und
  **CLI-Dateiargument** (`skyview <datei>`, z. B. „Öffnen mit" aus dem
  Dateibrowser) über `openFile(…, setRoot=true)`. Nebenbei behoben:
  `skyview_open_image` änderte bisher implizit das Sitzungs-Root — MCP darf
  das Root nie ändern. SV `.` = zuletzt per Root-Button/Menü/CLI gewähltes Root.
- **Doku:** mission.md Kernprinzip 13, roadmap.md Phase 17 (AG11),
  `konzepte/MCP-Server.md` §3/§3.1, `manual.md`. **Tests:** CTest 13/13 grün,
  tst_mcpserver 25/25 inkl. neuem `ag17PanelOpenDoesNotSetRoot`; bestehende
  Panel-/Navigations-Tests auf Menü-Öffnen-Semantik (`setRoot=true`) umgestellt.

## 2027-01-01 (Phase 17 AG10 — Verzeichnisregeln: Standard-/Root-/Arbeitsverzeichnis + Startverhalten, User-Entscheid 2027-01-01, 0.17.3; Spec `specs/2026-12-30-phase17-mcp-server-erweitert/` AG10)

- **Umgesetzt (Phase 17 AG10):**
  Verzeichnismodell präzisiert — **Standard-Verzeichnis** (persistiert
  `dirguard/defaultDir`: leer / `.` = Root der letzten Sitzung dieser Instanz /
  direkter Pfad), **Root-Verzeichnis** (nur User per GUI: Button
  „Root-Verzeichnis wählen" oder Datei öffnen; nie per MCP), **Arbeitsverzeichnis**
  (Basis aller relativen Dateioperationen; bei Root-Wahl = Root; wechselbar durch
  User im Bilddateifenster und per MCP innerhalb des Root-Baums).
- **Startverhalten (Matrix):** User-Start + MCP aus + leeres Standard-Verzeichnis →
  keine Aktivität; User-Start + MCP aktiv + leer → User-Prompt (Hinweis MCP-Server
  aktiv) + Dialog zum Setzen des Standard-Verzeichnisses
  (`MainWindow::promptStandardDirAtStartup`, Aufruf aus `main.cpp` nach dem
  MCP-Start, Dialog = Verzeichnisauswahldialog neben dem Einstellungsfeld);
  MCP-Start (stdio `--mcp` oder http) + leer → Prompt + **Unterdrückung sämtlicher
  Datei-/Verzeichnisaktionen des MCP** bis der User per GUI ein Root setzt
  (GUI bleibt bedienbar). `.` → letzte Sitzung, Pfad → Pfad (jeweils Root **und**
  Arbeitsverzeichnis); nicht mehr existierendes Verzeichnis → wie „leer"
  (`MainWindow::applyDirDefaultAtStartup`, Fallback 2027-01-01).
- **MCP-Unterdrückung ohne Root:** alle dateibezogenen Tools
  (`skyview_open_image`, `skyview_save_image_as`, `skyview_fs_*`, `skyview_file_*`,
  `skyview_set_working_dir`) liefern `isError` „kein Root-Arbeitsverzeichnis
  gesetzt" (`DirGuard` → `root_not_set`, Meldung in `McpBridge`); reine Lese-Tools
  (`skyview_get_root_dir`/`_get_working_dir`, Toggles, Bild lesen, MTF) bleiben
  verfügbar. Bestehende MCP-Einschränkungen gelten unverändert.
- **Doku:** mission.md Kernprinzip 13, roadmap.md Phase 17 (AG10),
  `konzepte/MCP-Server.md` §3.1, `manual.md`. **Tests:** CTest 13/13 grün,
  tst_mcpserver 24/24 inkl. neuem `ag17DirDefaultStartupAndSuppression`.

## 2026-12-30 (Phase 17 AG9: Root-Arbeitsverzeichnis, Branch `feature/2026-12-30-phase17-mcp-server-erweitert`)

- **Umgesetzt (User-Entscheid 2026-12-30):** Zweistufiges Verzeichnismodell
  (Constitution mission.md Kernprinzip 13 + Phase-17-Specs AG9):
  **Root-Arbeitsverzeichnis** (nur per GUI setzbar — Button „Root-Verzeichnis
  wählen" im Bilddateifenster oder Datei → Öffnen) und **Arbeitsverzeichnis**
  (gleich/unterhalb Root; wechselbar per User-Doppelklick/„.." und per neuem
  MCP-Tool `skyview_set_working_dir`; „.." im Root nicht angezeigt). Alle
  Datei-/Verzeichniszugriffe laufen über eine zentrale Prüffunktion
  `DirGuard` mit Actor-Parameter (`User`/`Mcp`): MCP-Dateioperationen nur
  innerhalb des Root-Baums, Root nie per MCP setzbar. Info-Tools
  `skyview_get_working_dir` / `skyview_get_root_dir`. Persistiertes
  Default-Feld unter Einstellungen → Allgemein → Bilddateien
  (leer / `.` = letzte Session / direkter Pfad). **Zentrale Prüffunktion
  `src/DirGuard.{h,cpp}`** mit Actor-Parameter (`User`/`Mcp`); alle Datei- und
  Verzeichniszugriffe laufen darüber. **GUI:** Button „Root-Verzeichnis wählen"
  (ersetzt Arbeitsverzeichnis-Dialog), Doppelklick/Enter auf Ordner/„.." wechselt
  das Arbeitsverzeichnis innerhalb des Root, „.." im Root nicht angezeigt,
  Datei → Öffnen setzt Root = Arbeitsverzeichnis = Dateiverzeichnis, User-
  „Speichern unter" außerhalb Root abgelehnt. **MCP:** neue Tools
  `skyview_set_working_dir` / `skyview_get_working_dir` / `skyview_get_root_dir`
  (gesamt 24 Tools); alle dateibezogenen Tools auf den Root-Baum beschränkt;
  MCP setzt Root nie und schreibt nie QSettings (`fromMcp`-Flag). Doku:
  mission.md, konzepte/MCP-Server.md, manual.md, CLASS-DIAGRAM.md,
  Phase-17-Specs (requirements/plan/validation AG9). **Tests:** CTest 13/13 grün
  (tst_mcpserver 23/23 inkl. `ag17Ag9RootWorkingDir`, tst_filepanel inkl.
  `ag9DirActivatedNavigates`).

## 2026-12-30 (Phase 17: MCP Server erweitert, Branch `feature/2026-12-30-phase17-mcp-server-erweitert`, Release 0.17.0)

- **17 neue MCP-Tools (gesamt 24):** `skyview_mtf_get`/`skyview_mtf_set`
  (direkt/OK-Semantik) **und** `skyview_mtf_apply`/`skyview_mtf_ok`/`skyview_mtf_cancel`
  (User-Entscheid 2026-12-30 (4.): MTF-Session wie GUI-Dialog — „Anwenden"
  kumulativ auf `m_Process` ohne Dirty, erst „OK" spielt per Replay nach
  `m_current`; „Abbrechen" setzt die History zurück),
  (MTF-Histogrammtransformation lesen/setzen; Manipulation mit Dirty-Flag wie
  GUI-OK; bei Dirty-Flag oder laufender MTF-Sitzung Fehler — keine
  GUI-Rückfrage aus MCP), `skyview_fs_list`/`skyview_fs_tree`/`skyview_fs_mark`
  (Bilddateiliste/Verzeichnisbaum auslesen, Markierung setzen/lesen — nur
  Sitzung), `skyview_fs_mkdir`/`skyview_fs_rmdir` (Verzeichnis anlegen; löschen
  nur bei leer), `skyview_fs_move`/`_copy`/`_delete`/`_symlink` (explizite
  Dateiliste als Argument) und `skyview_file_move`/`_delete`/`_symlink`
  (Einzeldatei).
- **Harte Regeln unverändert (Kernprinzip 13):** nur relative Pfade
  innerhalb/unterhalb des Arbeitsverzeichnisses (McpPathGuard, Symlink-Ziele
  müssen innerhalb auflösen), nie überschreiben (Kollision → isError), nie
  QSettings ändern, nie Arbeitsverzeichnis wählen; Löschen ohne GUI-Rückfrage.
  Windows: Symlinks benötigen Admin-Rechte oder Entwicklermodus
  (`ERROR_PRIVILEGE_NOT_HELD`), Fehlermeldung entsprechend; in `manual.md`
  dokumentiert.
- **Tests:** tst_mcpserver erweitert (AG17: MTF get/set + Dirty→Fehler,
  fs_list/tree/mark, mkdir/rmdir, fs_-Ops inkl. Kollisionen + Symlink,
  file_-Ops, Settings-Snapshot über alle neuen Tools). CTest grün.

## 2026-12-30 (Phase 16 abgeschlossen: MCP Server integration, Branch `feature/2026-12-30-phase16-mcp-server`)

- **MCP-Server (Kernprinzip 13):** skyview ist selbst MCP-Server (SDK
  Neumann-Labs/mcp-cpp v0.1.0, C++20). Transporte: **stdio** (Client startet
  skyview als Subprozess) **+ HTTP auf 127.0.0.1** (Streamable HTTP, Loopback,
  pro Instanz freier OS-Port; Registry `$XDG_RUNTIME_DIR/skyview-mcp.json` mit
  fortlaufend nummerierten Instanzen `skyview-<n>` inkl. pid/port/url, Locking via
  QLockFile + Stale-Cleanup über PID-Lebendcheck) — externe Clients können so eine
  **laufende** Instanz steuern (User-Entscheid 2026-12-30). Der Instanzname
  `skyview-<n>` erscheint im Fenstertitel, solange der MCP-Server läuft.
- **Start:** Checkbox Einstellungen → MCP → Sektion „MCP Server“ (persistiert
  `mcp/serverEnabled`, Default aus) und CLI-Flag `--mcp`. Source in `src/mcp/`.
- **Tools (7):** `skyview_toggle_autostretch` / `_debayer` / `_clipping`
  (Toggle: ohne „on“ wird gewechselt, mit „on“ gezielt gesetzt; nicht-persistierend),
  `skyview_set_channel` (rgb/r/g/b), `skyview_get_image` (m_current/m_Process/
  m_original inkl. Metadaten, Historie, PNG-Preview + raw verlustfrei),
  `skyview_open_image` / `skyview_save_image_as` (nur relative Pfade innerhalb
  des Arbeitsverzeichnisses via `McpPathGuard`; nie überschreiben).
- **Harte Regeln:** nie QSettings/persistierte Einstellungen ändern, nie
  Arbeitsverzeichnis wählen, nie Quelldatei überschreiben — per Unit-Test
  (Settings-Snapshot über alle Tools) verifiziert. CTest 13/13.

## 2026-12-29 (Phase 15 abgeschlossen: Debayering, Branch `feature/2026-12-29-phase15-debayering`)

- **Debayering (Kernprinzip 12):** Beim Einlesen wird anhand Dateityp +
  Metadaten erkannt, ob ein Bild debayer-fähig ist (FITS/XISF `BAYERPAT`/
  `CFAPATTERN`/`COLORTYP`, TIFF `PhotometricInterpretation`=CFA, ARW via
  libraw `filters`; JPG/PNG/BMP/HEIF = RGB). Ergebnis als `DebayerInfo`
  (`possible`/`pattern`) im `ImageDocument`.
- **9 Demosaic-Algorithmen** (RCD Default, VNG4, AMAZE, AHD, DCB, HPHD,
  IGV, LMMSE, Fast Debayer) in `src/Debayer.*` — intern float-Puffer [0,1],
  Ausgabe RGBX64 (16-Bit) oder RGBX32FPx4 (HQ-Float).
- **Einstellungen → Allgemein → Sektion „Debayer":** Autodebayering an/aus
  (Default aus) + Pattern [Auto, RGGB, BGGR, GBRG, GRBG] + Algorithmus,
  persistiert via QSettings.
- **Toolbar-Toggle „B" (Strg+B):** nicht-persistentes Umschalten, ausgegraut
  wenn kein Debayering möglich; Startwert aus Menü-Einstellung.
- **Grundsatzentscheidung 2026-12-29:** Debayering ist ein **fundamentaler
  Eingriff auf die Bilddaten** — Umsetzung beim **Einlesen auf `m_original`**
  (aktiv → debayered, inaktiv → Rohbild), **kein History-Eintrag**, **kein
  Dirty-Flag, keine Speicher-Rückfrage** (Kernprinzip 12/2). Toggle (Strg+B)
  lädt die Datei mit neuer Debayer-Vorgabe neu (bei Manipulationen Rückfrage auf
  Verwerfen; während laufender Manipulation gesperrt). Toolbar-Reihenfolge:
  Autostretch, Debayer, Histogramm, Clipping, Star Detection, DateinamenMenü
  (alle gleiche Größe). Menü-Label „debayer" + persistierte Rückfrage-Checkbox
  („Nein" gilt nur für dieses Bild).
- **Tests:** `tst_debayerinfo` (Erkennung), `tst_debayer` (9 Algorithmen,
  Kantenfälle 2×2/1×N/N×1, R/G/B-Konsistenz, FPx4), `debayerAg3Ag4`/`debayerAg5`
  in `tst_mainwindow` (UI, Persistierung, Historie, kein Dirty-Flag).
- **Testbilder:** `testdata/test-linear-rgb.fits` (RGB), `testdata/linear-ndb-16i.fits`
  (non-debayered, BAYERPAT=RGGB).
- **Version 0.15.0** (Phasenabschluss-Regel: Minor = Phasennummer).
- **2026-12-29 (Nachbesserung Phase 15):** Sektion **„Stretch"** liegt jetzt in
  **Einstellungen → Allgemein** (oberhalb von „Debayer“), nicht mehr als eigenes
  Untermenü; Hinttext (statusTip + Tooltip auf Zeile/Checkboxen) ergänzt.
  **Hinttexte allgemein:** Statusleiste wird angelegt (`statusBar()`), damit
  `statusTip` sichtbar wird; `setRowHint()` setzt den Hint zusätzlich als
  Tooltip auf Einstellungs-Zeilen und deren Kind-Widgets (Sprache, HQ Mode,
  Bilddateien, Stretch, Debayer, Werkzeugleiste). Busy-Cursor beim Laden auf
  den eigentlichen Lesevorgang begrenzt (Rückfrage-/Fehler-Dialoge zeigen
  wieder normalen Mauszeiger).
- **2026-12-29 (Nachbesserung): Busy-Cursor beim Laden ereignisgetrieben:** Nach der
  Debayer-Rückfrage (normaler Cursor) wird der Warte-Cursor bis nach den Draw-Events
  gesetzt — Bild inkl. Clipping (derselbe paintEvent) und, falls eingeblendet, die
  Histogramm-Leiste; danach Rücksetzung (eventFilter auf `ImageView`/`HistogramWidget`,
  Fallback-Timer 5 s, Destruktor räumt auf).
- **2026-12-29 (Bugfix ARW-Debayering):** `streched-rgb-16i.ARW` (RGB-Inhalt im ARW-Container)
  wurde fälschlich debayert. Ursache: libraw setzt `idata.filters` für Sony-ARW immer auf
  die Sensor-Bayer-Maske. Kriterium verschärft: ARW nur debayer-fähig bei
  `colors == 1 && filters != 0` (echtes ein Kanäles CFA-Roh); `ArwLoader` exportiert
  dafür zusätzlich `librawColors`. Regressionstest `arwRgbContentNotDebayerable`. Deckt Debayern, Autostretch und Anzeige ab.

## 2026-12-29 (Windows-Installer: manual.md/LICENSE als Lieferartefakte, Branch `main`)

- **Phase-14-Nachzug `packaging-win/build-installer.ps1`:** Der Windows-Installer
  enthielt `manual.md` und `LICENSE` nicht — der Handbuch-Dialog (Hilfe →
  „Handbuch“) zeigte in installierten Windows-Builds „Handbuch nicht gefunden“,
  da `MainWindow::manualFilePath()` unter Windows nur `applicationDirPath()`
  (neben `skyview.exe`) als Quelle kennt. Das Skript kopiert jetzt `manual.md`
  und `LICENSE` aus dem Repo-Root in das Staging-Verzeichnis (die Inno-Setup-Datei
  `skyview.iss` übernimmt `StageDir\*` unverändert nach `{app}`), bricht mit
  klarer Fehlermeldung ab, falls eine der Dateien im Repo-Root fehlt, und prüft
  beide Dateien in der Deployment-Vollständigkeitsprüfung vor dem ISCC-Lauf.
  `validation.md` (Phase 14) fordert den Nachweis jetzt auch für den
  Windows-Installer. **Offen (app-seitig, separater Change):**
  `MainWindow::licenseFileUrl()` hardcodet weiterhin `file:///usr/share/doc/skyview/LICENSE`;
  der Lizenz-Link im Über-Dialog ist unter Windows damit auch mit ausgelieferter
  `LICENSE` nicht auflösbar.

## 2026-12-29 (CI-Fix macOS wiederholt: pixelValuesOverlay, Branch `feature/2026-12-29-phase14-readme-und-manual`)

- **Analyse des wiederkehrenden macOS-Fails** (`tst_mainwindow::pixelValuesOverlay`,
  `label->isVisible()` == false auf macos-latest/Qt 6.12): Das Pixel-Label der
  Werkzeugleiste setzte die Sichtbarkeit beim Start nicht explizit — auf macOS
  war es nach `show()` hidden. **Fix (bereits in Phase 12 committed, hier
  verifiziert):** `setupToolBar()` setzt `m_pixelLabel->setVisible(...)` und
  `m_pixelAction->setVisible(...)` explizit direkt nach `addWidget`.
  Debugging lokal zeigte außerdem, dass `QToolBar`-Relayouts das hidden-Flag
  von Widget-Items eigenmächtig ändern (QTBUG-35768) — deshalb bleiben die
  Test-Assertions bei `isVisible()` und die App-Logik (removeAction bei „aus“,
  Re-Add bei „an“) unverändert. CTest 10/10 grün.

## 2026-12-29 (Versionierung: Minor = Phasennummer, Branch `feature/2026-12-29-phase14-readme-und-manual`)

- **Neue Versionsregel (User-Entscheid 2026-12-29):** Die alte Minor-Bündelung
  (Phasen 9–18 → gemeinsames Release 0.9.0, User-Entscheid 2026-12-16) ist
  **aufgehoben**. Beim **Abschluss einer Phase** wird die Minor-Nummer auf die
  **Phasennummer** gesetzt: `CMakeLists.txt` jetzt **0.14.0** (Phase 14
  abgeschlossen); roadmap.md ergänzt die Release-Tags 0.10.0–0.14.0 für die
  Phasen 10–14; Regel in `specs/tech-stack.md` „Versionierung und Repository"
  dokumentiert.

## 2026-12-29 (Phase 14: Readme und Manual, Branch `feature/2026-12-29-phase14-readme-und-manual`)

- **Handbuch `manual.md` (mission.md Kernprinzip 11, roadmap.md Phase 14,
  User-Entscheid 2026-12-29):** Kurzbeschreibung und Shortcut-Tabelle aus der
  README in das neue Dokument `manual.md` (Repo-Root) überführt; README verweist
  auf das Handbuch. `manual.md` mit Gliederung Allgemein / Oberfläche /
  Funktionen / Einstellungen / Shortcut-Tabelle — **keine User-Entscheidungen,
  keine Änderungshistorie** (Anleitung für die aktuelle Version; Versionsbezug
  über CHANGELOG). Auslieferung als Lieferartefakt: CMake installiert `manual.md`
  und `LICENSE` nach `share/doc/skyview/`.
- **Menü Hilfe → „Handbuch" (erster Eintrag):** zeigt die ausgelieferte
  `manual.md` in einem Dialog gerendert an (`QTextBrowser`/`setMarkdown`);
  Quelle: `/usr/share/doc/skyview/manual.md`, Fallback Dev-Lauf: Repo-Datei.
- **Hilfe → „Über skyview":** zusätzlich Lizenz-Hinweis (GPL v3) mit klickbarem
  `file://`-Link auf `/usr/share/doc/skyview/LICENSE` (RichText).
- Übersetzungen de/en („Handbuch"/„Manual", Lizenz-Hinweis); Tests
  `helpMenuManualAndLicense` (erster Hilfe-Eintrag, Lizenz-Link, gerendertes
  Handbuch). CTest 10/10 grün.

## 2026-12-29 (CI-Fix macOS: Pixel-Label Sichtbarkeit, Branch `feature/2026-12-29-phase12-bilddateifenster-markieren-loeschen-verschieben`)

- **Fix für GitHub Action `macos-latest` (Qt 6.12.1, arm64):** `tst_mainwindow::pixelValuesOverlay`
  schlug fehl (`label->isVisible()` == false beim Default „an"). Ursache: Das
  Pixel-Label der Werkzeugleiste setzte die Sichtbarkeit beim Start nicht explizit.
  Fix in `MainWindow::setupToolBar()`: `m_pixelLabel->setVisible(m_pixelValuesVisible)`
  und `m_pixelAction->setVisible(m_pixelValuesVisible)` direkt nach `addWidget`.
  CTest lokal 10/10 grün.

## 2026-12-29 (Phase 12: Bilddateifenster — Markieren, Löschen, Verschieben, Branch `feature/2026-12-29-phase12-bilddateifenster-markieren-loeschen-verschieben`)

- **Bilddateifenster: Markieren/Löschen/Verschieben (User-Entscheid 2026-12-28,
  mission.md Kernprinzip 10, roadmap.md Phase 12):** `FilePanelWidget` erhält eine
  Menge markierter Dateipfade (`QSet<QString> m_selectedFiles`, nur Sitzung, nicht
  persistiert) mit sichtbarer Hervorhebung (fett + eigener Hintergrund
  `QPalette::ToolTipBase`, damit sie sich deutlich von der Markierung des
  angezeigten Bildes — `QTreeWidget::currentItem` mit Style-Highlight —
  unterscheidet; Ergänzung 2026-12-29), die über
  Bildwechsel erhalten bleibt. **Strg + linke Maustaste** auf einen Dateinamen
  toggelt die Markierung (lädt nicht), **Strg+M** toggelt die Markierung des aktuell
  angezeigten Bildes. Eigene **Menüleiste (QToolBar)** im Panel mit drei Icon-Buttons
  in der Reihenfolge **Arbeitsverzeichnis wählen** (`SP_DirOpenIcon` — Ordner-Dialog,
  wechselt das Arbeitsverzeichnis des Panels, demarkiert alle Markierungen, Bild bleibt
  geladen; Ergänzung 2026-12-29), **Verschieben** (`SP_ArrowForward`) und **Löschen**
  (`SP_TrashIcon`); Verschiebe-/Lösch-Button sind **ausgegraut, solange keine Datei
  markiert ist** (`updateActionStates()`). **Korrektur 2026-12-29:** Der Marker
  (CurrentItem) in der Bilddateiliste steht auf dem angezeigten Bild (< / >) oder
  wird per Mausklick / Pfeiltasten ↑/↓ unabhängig vom angezeigten Bild bewegt;
  **Strg+M toggelt die Markierung des Dateinamens unter dem Marker**
  (`FilePanelWidget::toggleCurrentFileSelected()` nutzt `QTreeWidget::currentItem`,
  Fallback `m_currentFile`). **Ergänzung 2026-12-29:** **Strg + linke Maustaste +
  Ziehen** über Dateinamen markiert alle überfahrenen Einträge (EventFilter auf dem
  Viewport; reiner Strg+Klick toggelt weiterhin); **Kontextmenü per rechter Maustaste**
  über der Liste mit **Alle markieren** / **Alle entmarkieren** (Korrektur 2026-12-29: zuvor „Demarkiere alle“) / **Löschen…** /
  **Verschieben…** (Einzeldatei unter dem Cursor: `MainWindow::deleteSingleFile` mit
  Rückfrage, `MainWindow::moveSingleFile` mit Zielordner-Dialog; Menü über
  `buildContextMenu()` testbar ohne modales `exec`). **Entf** (im
  Panel, `WidgetWithChildrenShortcut`) oder Lösch-Button löscht markierte Dateien
  nach **Rückfrage** (Anzahl + Namen, `QMessageBox`, positive Bestätigung) via
  `QFile::remove` mit Busy-Cursor und aktualisiert die Liste; ohne Markierung nur
  Hinweis „Keine Datei markiert". **Beim Wechsel des Arbeitsverzeichnisses werden alle Markierungen in der
  Bilddateiliste demarkiert** (Ergänzung 2026-12-29,
  `FilePanelWidget::clearSelection()` in `MainWindow::openFile` bei geändertem
  `m_workingDir`). **Strg+V** oder Verschiebe-Button öffnet einen
  **Zielordner-Dialog** (`QFileDialog`, Directory-Modus; neues Verzeichnis per
  rechter Maustaste möglich) und verschiebt via `QFile::rename` (nicht kopieren) mit
  Busy-Cursor; ohne Markierung ebenfalls nur Hinweis. Shortcuts Strg+M / Entf /
  Strg+V in der Shortcut-Tabelle `README.md` gepflegt. Tests `tst_filepanel`
  (16 Testfälle: Strg+Klick-Toggle, Strg+M, Persistenz über Bildwechsel,
  Demarkierung bei Arbeitsverzeichnis-Wechsel, Unterscheidbarkeit Dateiauswahl
  vs. angezeigtes Bild, Hervorhebung, Button-Reihenfolge + Ausgrauen ohne
  Markierung, Arbeitsverzeichnis-Auswahl, Strg-Ziehen markiert Überfahrene,
  Kontextmenü Alle markieren/Demarkiere alle + Einzeldatei-Signale,
  Löschen mit/ohne Markierung, Verschieben, Wiring, Rückfrage, Einzeldatei-Löschen
  mit/ohne Bestätigung);
  Shortcut-Anzahl in `tst_mainwindow` 16 → 18. CTest 10/10 grün.

## 2026-12-27 (Phase 12: Histogramm X-Achse Helligkeitsstufen, Branch `feature/2026-12-27-phase12-histogram-mtf-verbesserungen`)

- **X-Achse der Histogramm-Leiste optional in Helligkeitsstufen beschriftet**
  (User-Entscheid 2026-12-27): Checkbox **„Helligkeitsstufen (X-Achse)“** unter
  Einstellungen → Overlay → Sektion „Histogramm", **Default aus**, persistiert
  (`overlay/histogramXLabels`). 10 Teilstriche, Wert = Helligkeit an der
  Achsposition (linear; Skala je 16Bit-Checkbox: 0–255 bei 256 Bins, 0–65535 bei
  65536 Bins — Korrektur 2026-12-27, auch Hover-Tooltip); der Graph macht unten
  Platz für die Werte; **letzter Beschriftungswert rechtsbündig** an der Graph-Kante
  (User-Entscheid 2026-12-27).
  Tests `xLabelsShownOnDemand` + `histogramXLabelsOption` + `xScaleFollowsBinCount`;
  CTest 9/9 grün.

## 2026-12-27 (Phase 12: Histogramm X-Achse log2 entfernt, Branch `feature/2026-12-27-phase12-histogram-mtf-verbesserungen`)

- **Histogramm X-Achse log2 entfernt (User-Entscheid 2026-12-27):** Checkbox
  „Log2 (X-Achse)“, `overlay/histogramLog2X`, `HistogramWidget::setLog2X()` und
  das log2-Mapping inkl. Tests (`log2XAxisMapping`, `log2XAxisNoRangesBeforeZero`,
  `log2XLabelsWithTestImage`, `histogramLog2XOption`) und Doku (mission.md,
  roadmap.md, plan.md AG8, README) wurden vollständig entfernt — die X-Achse ist
  wieder **linear**. Verbleibend: X-Achsen-Beschriftung in Helligkeitsstufen
  (linear: 0, 7282, …, 65535). CTest 9/9 grün.

## 2026-12-27 (Phase 12: Bildwechsel-Shortcuts ←/→, Branch `feature/2026-12-27-phase12-histogram-mtf-verbesserungen`)

- **Bildwechsel-Buttons `<`/`>` mit Shortcuts Pfeiltaste links (←) / rechts (→)**
  (User-Entscheid 2026-12-27; genehmigte Ausnahme von der globalen
  Shortcut-Regel, in mission.md Kernprinzip 9 und README Shortcut-Tabelle
  dokumentiert). Umsetzung: Shortcut an den Toolbar-Actions, `triggered` →
  `loadAdjacentImage(±1)` (QPushButton im QToolBar feuert bei Shortcut nicht
  `clicked`), Hinweis im Tooltip. Tests: Shortcut-Anzahl 16, Pfeiltasten als
  Ausnahme in der Regelprüfung, Action-Trigger löst Bildwechsel aus. CTest 9/9 grün.

## 2026-12-27 (Phase 12 AG6 Umbau, Branch `feature/2026-12-27-phase12-histogram-mtf-verbesserungen`)

- **Bilddatei-Fenster umgebaut (User-Entscheid 2026-12-27):** Sektion
  **„Bilddateien" liegt in Einstellungen → Allgemein ÜBER „Werkzeugleiste"** und
  enthält **beide persistierten Parameter**: Checkbox „Bilddatei-Fenster
  anzeigen" (`filepanel/visible`, Default aus) und „Breite" (120–480 px,
  Default 200, `filepanel/width` = Vorgabe beim Öffnen). Das Panel ist **in X
  über einen QSplitter änderbar** — Ziehen mit der Maus wird **nicht persistiert**
  (weder `filepanel/width` noch die Vorgabe-Spinbox; nur Programmlaufzeit,
  User-Entscheid 2026-12-27). In der Sektion
  **„Werkzeugleiste"** steuert die persistierte Checkbox „Bilddatei-Fenster (📁)"
  (`toolbar/filePanel`, Default sichtbar) nur die **Anzeige des 📁-Toggles** in
  der Werkzeugleiste. Der Toolbar-Toggle 📁 und der Shortcut **Strg+F** sind
  **nicht persistiert** — sie gelten nur für die laufende Instanz/Sitzung und
  ändern die persistierte Menü-Checkbox in „Bilddateien" nicht. Korrektur
  2026-12-27: 📁-Toggle jetzt gleiche Größe wie die übrigen Toggle-Buttons
  (A/H/●/★). CTest 9/9 grün.

## 2026-12-27 (Phase 12 AG6, Branch `feature/2026-12-27-phase12-histogram-mtf-verbesserungen`)

- **Bilddatei-Fenster rechts (Phase 12 AG6, Kernprinzip 9):** neues Widget
  `FilePanelWidget` (QTreeWidget, sortierbar nach Name/Dateityp, Rollbalken rechts)
  rechts im Zentral-Widget; Liste der lesbaren Bilddateien im Arbeitsverzeichnis,
  Markierung des aktuellen Bilds synchron zu `<`/`>`, Klick lädt die Datei. An/aus
  über Einstellungen → Allgemein → Sektion „Bilddateien" (persistiert
  `filepanel/visible`, Default aus), Toolbar-Toggle 📁 (Klick nicht persistiert,
  User-Entscheid 2026-12-19) und Shortcut **Strg+F**. README (Kurzanleitung +
  Shortcut-Tabelle), CLASS-DIAGRAM.md aktualisiert. Unit-Test `filePanelAg6`;
  CTest 9/9 grün.

## 2026-12-27 (Phase 12: AG3 revertiert, Menü-Abstände, Branch `feature/2026-12-27-phase12-histogram-mtf-verbesserungen`)

- **Kanalwahl-Toggle im MTF-Fenster wieder entfernt** (User-Entscheid 2026-12-27:
  nicht gewollt) — Kanalwahl nur über die Farb-Checkboxen R/G/B; Test
  `channelToggleButtonRgbEinzeln` entfernt, Specs entsprechend markiert.
- **Vernünftige Abstände in den Menüs:** Sektions-Überschriften (zentrierte
  QLabel-Zeilen) jetzt mit Rand (6, 6, 6, 2); alle Sektions-Zeilen in
  „Einstellungen" konsistent mit (6, 4, 6, 4) statt (6, 2, 6, 2); die
  Sprach-Auswahl (QComboBox) sitzt in einer eigenen Zeile mit Rand.

## 2026-12-27 (Phase 12 AG2–AG5, Branch `feature/2026-12-27-phase12-histogram-mtf-verbesserungen`)

- **MTF-Fenster: Rückfrage bei OK ohne „Anwenden" (Phase 12 AG2, User-Entscheid
  2026-12-19):** Wurde per „Anwenden" gestreckt, danach ein Schieberegler verändert
  und OK gedrückt, erscheint die Rückfrage „Änderung anwenden?" (Ja/Nein); bei Ja wird
  die aktuelle Einstellung zusätzlich übernommen (History-Eintrag). Umsetzung in
  `MainWindow` (`m_paramsDirty`/`m_iterativeApplied`); Parameter/Maske werden vor
  der QMessageBox ausgelesen, da die eingebettete Eventloop das Dialogfenster
  (WA_DeleteOnClose) löschen kann. Unit-Test `okWithoutApplyAsksAndApplies`.
- **MTF-Fenster: Kanalwahl-Toggle (Phase 12 AG3):** zusätzlicher Toggle-Button
  „RGB" ↔ „einzeln" neben den Farb-Checkboxen R/G/B; synchronisiert mit den
  Checkboxen. Unit-Test `channelToggleButtonRgbEinzeln`.
- **MTF-Fenster: gesetzte Farb-Checkbox hervorgehoben (Phase 12 AG4,
  User-Entscheid 2026-12-19):** aktivierter Indicator jetzt mit 2px statt 1px
  schwarzem Rand (Stylesheet in `StretchDialog`).
- **Sprachauswahl als Dropdown (Phase 12 AG5):** Einstellungen → Allgemein →
  „Sprache" jetzt als QComboBox (Deutsch/English) statt zweier Radio-Actions;
  Persistierung via QSettings unverändert. Test `languageSelectionAg3` angepasst.
- CTest 9/9 grün (29/29 in tst_mtfstretch).

## 2026-12-27 (Phase 12 AG1, Branch `feature/2026-12-27-phase12-histogram-mtf-verbesserungen`)

- **Histogramm-Kammfilter korrigiert (Phase 12 AG1):** Der Kammfilter (Median,
  Fenster 3) wirkt jetzt **vor dem Summen-Pooling auf die Roh-Bins** statt auf die
  gepoolten Pixelspalten (`HistogramWidget::paintEvent`). Analyse am Testbild
  `test-histogramm-auto-linear-rgb-16i.tiff`: Der Kammeffekt sitzt in den Roh-Bins
  (3296 Vorzeichenwechsel), pre-pool glättet Median 3 deutlich besser als post-pool.
  Nur Anzeige — Tooltip/Rohdaten bleiben ungefiltert (Kernprinzip 8). Neuer Unit-Test
  `combFilterBeforePooling`; CTest 9/9 grün.

## 2026-12-27

- **Phase 11 „Manipulationshistorie" umgesetzt (Branch
  `feature/2026-12-27-phase11-manipulationshistorie`, Spec
  `specs/2026-12-27-phase11-manipulationshistorie/`, mission.md Kernprinzip 7)**:
  - `OriginalDocument : ImageDocument` (Originalbild + chronologische
    `QList<Manipulation>`; `Manipulation` = Typ + Parameter, erweiterbar für
    alle bildmanipulierenden Funktionen) mit deterministischem `replay()`.
  - MTF: Vorschau läuft auf `m_Process` und wird während der Manipulation im
    Bild-Fenster angezeigt (`ImageView::replaceDocument`, Zoom bleibt bei
    gleicher Größe erhalten); `m_current` wird erst bei OK per Replay neu
    erzeugt (Dirty-Flag nur bei nicht-leerer History); Abbrechen rollt die
    History zurück. „Anwenden" hängt History-Einträge an.
  - Autostretch allein erzeugt keine History-Einträge (Kernprinzip 2); wird bei
    aktivem Autostretch eine Transformation auf dem gestreckten Bild angewendet,
    wird Autostretch als eigener erster History-Eintrag (Typ Autostretch +
    Auto-Parameter) aufgenommen (User-Entscheid 2026-12-27); neues Bild
    laden löscht die Historie.
  - Menü Funktionen → erster Eintrag **„Historie…"**: chronologische Liste,
    „Anwenden" (bis gewähltem Stand, jüngere Historie löschen) und „Schließen".
  - Neuer Test `tst_history` (History anlegen/kürzen/löschen, Replay ==
    Live-Pfad pixelgleich, Autostretch ohne Eintrag, Löschen beim Laden);
    CTest 9/9 grün.

## 2026-12-24

- **Phase 10 „HQ Mode" abgeschlossen (AG1–AG12, Branch
  `feature/2026-12-23-phase10-hq-mode`)**: AG6 Smart-Pointer-Umstellung
  (`m_original`/`m_current`/`m_Process` als `unique_ptr<ImageDocument>`, inkl.
  ImageView-Renames), AG8 Histogramm FPx4 (Bins über [0,1]), AG9 MTF/Autostretch
  FPx4 (Float [0,1], kein /65535), AG10 Clipping FPx4 (Schwellen /1.0), AG11
  Speichern verlustfrei + Format-/Pixelformat-Wahl („Speichern" = Einleseformat,
  „Speichern unter…" wahlfrei, Default Einlese-Pixelformat, 8-Bit-Formate
  inaktiv), AG12 Pixelwertanzeige-Doku (volle Präzision aus dem Dokument).
  Toolbar-Kurzinfo zeigt Quell-Bittiefe/-Typ der Datei (Metadaten
  `sourceBitDepth`/`sourceDataType`). CTest 8/8 grün. Release gemäß
  User-Entscheid 2026-12-16 gebündelt (0.9.0), Version unverändert.

## 2026-12-23

- Spec (User-Entscheid 2026-12-23): **neue Phase 10 „HQ Mode" (High Quality
  Mode)** in `specs/roadmap.md` eingeschoben; alle bisherigen Phasen ab 10 um 1
  nach hinten (Sternenerkennung 11, Tilt 12, Sättigung 13, Synchronbetrieb 14,
  Curves 15, GHS 16, Arc-Sinus 17, Platesolve 18); Querverweise in roadmap.md,
  tech-stack.md, README.md angepasst; Detail-Spec
  `specs/2026-12-23-phase10-hq-mode/` angelegt
  (Branch `feature/2026-12-23-phase10-hq-mode`)

- Phase 10 AG1–AG5 umgesetzt (Branch `feature/2026-12-23-phase10-hq-mode`):
  HQ-Mode-Einstellung (Einstellungen → Allgemein → „HQ Mode", Default aus,
  QSettings `hqmode/enabled`); `ImageIO/IImageLoader::load` mit `hqMode`-Parameter;
  FITS/XISF/TIFF liefern >16-Bit-Quellen (Int 32/64, Float) bei HQ an als
  `Format_RGBX32FPx4` (normiert [0,1], Mono repliziert), sonst 16-Bit-Pipeline
  wie bisher; `ImageView` mappt FPx4 nur zur Anzeige auf 8 Bit; Toolbar-Badge
  „HQ" zeigt Status der geladenen Datei; CTest 8/8 grün (tst_hqmode neu)

## 2026-12-19

- Phase 9 abgeschlossen (Release 0.9.0): Menü-Verdrahtung — Datei-Menü
  Strg+O/S/Alt+S, Menü „Anzeige“ (Strg+1–4, Strg+L), Shortcut-Hinweise grau
  rechts (QProxyStyle + graue Labels in Sektions-Zeilen), Einstellungen →
  Allgemein (Sprache: Default Systemsprache, live-Wechsel; Werkzeugleiste:
  Button-Sichtbarkeit persistiert), Sektion „Sternanalyse" in Overlay,
  AG5 Tastaturkurzbefehle gestrichen (Shortcuts fest vorgegeben);
  CTest 7/7 grün (feature/2026-12-19-phase9-menu-wiring)

## 2026-12-19

- Spec (User-Entscheid 2026-12-19): **Phase 9 AG5 „Tastaturkurzbefehle“ gestrichen** —
  Shortcutkeys sind fest im Programm vorgegeben (Doku: Shortcut-Tabelle README.md);
  AG5 aus Phase-9-Spec, roadmap.md Phase 9 und tech-stack.md entfernt, AG6 → AG5
  umnummeriert; globale Shortcut-Regel im Querschnitt bleibt unverändert

## 2026-12-19

- Phase 9 (Menü-Verdrahtung, Branch feature/2026-12-19-phase9-menu-wiring): AG3
  Sprachwahl — Einstellungen → **Allgemein** (erstes Untermenü; Reihenfolge
  Allgemein, Stretch, Overlay) → Sektion „Sprache“ mit Deutsch/English
  (User-Entscheid 2026-12-19). Default = **Systemsprache** (Fallback Deutsch),
  explizite Wahl persistiert (QSettings) und gewinnt gegenüber System;
  Wechsel **live** (Translator-Tausch + Menüleiste/Werkzeugleiste neu aufgebaut,
  LanguageChange an Top-Level-Widgets); i18n-qrc in skyview_core verlagert +
  Q_INIT_RESOURCE (sonst fehlen .qm in Test-Binaries); Unit-Test
  languageSelectionAg3; CTest 7/7 grün
- Phase 9 AG3 i18n-Fix: lupdate über alle Sources — 80 fehlende Strings in
  skyview_en.ts übersetzt (en) bzw. Source übernommen (de); lrelease baut .qm neu;
  Test prüft „Anzeige“→„View“ nach Live-Wechsel; CTest 7/7 grün
- Phase 9 (Menü-Verdrahtung): AG4 — Einstellungen → Allgemein → Sektion
  **„Werkzeugleiste“**: pro Toolbar-Button (A/H/Clipping/Sternanalyse/Bildwechsel/
  Werkzeugmenü) persistierte Checkbox (QSettings `toolbar/<key>`,
  Default sichtbar), Sichtbarkeit über die Toolbar-Actions, wird nach Neustart
  übernommen (User-Entscheid 2026-12-19); Pixelanzeige-Checkbox entfernt — redundant
  zu Overlay → Messen (User-Entscheid 2026-12-19); Unit-Test toolBarVisibilityAg4
  (6 Checkboxen); CTest 7/7 grün

## 2026-12-19

- Spec Phase 9 AG3 (User-Entscheid 2026-12-19): Sprachwahl in
  Einstellungen → **Allgemein** → Sektion **„Sprache“**; Default =
  **Systemspracheinstellung** (Fallback Deutsch), Wahl persistiert und
  gewinnt gegenüber System, Wechsel live; Menüreihenfolge Einstellungen:
  **Allgemein, Stretch, Overlay** — in roadmap.md (Phase 9 + Querschnitt),
  tech-stack.md, Phase-9-Spec und README dokumentiert
- Doku-Regel (User-Entscheid 2026-12-19): README `## Kurzanleitung` ist die
  kurze, menschenlesbare Bedienungsbeschreibung; jede neue Bedienung durch den
  Anwender (Features, Menüs, Shortcuts, UI-Verhalten) wird dort sofort
  dokumentiert — als Kernprinzip 6 in `specs/mission.md` und als Regel im
  Querschnitt von `specs/roadmap.md` aufgenommen; Kurzanleitung um einen
  kompakten Ablauf-Überblick ergänzt

## 2026-12-19

- Phase 9 (Menü-Verdrahtung, Branch feature/2026-12-19-phase9-menu-wiring): AG1
  Datei-Menü mit Shortcut-Hinweisen (grau rechts im Menü, Qt-Standard via
  `QAction::setShortcut`): Öffnen **Strg+O**, Speichern **Strg+S**, Speichern
  unter **Strg+Alt+S** (User-Entscheid 2026-12-18); Beenden ohne Shortcut
  (User-Entscheid 2026-12-19); Toolbar-Buttons zeigen Shortcut im Tooltip;
  Unit-Tests fileMenuShortcuts + toolBarTooltipsShowShortcuts; CTest 7/7 grün
- Phase 9 (Menü-Verdrahtung, Branch feature/2026-12-19-phase9-menu-wiring): AG2
  alle fensterweiten Phase-6/7-Shortcuts als sichtbare Menüeinträge — Menü
  **„Anzeige“** (Farbkanäle RGB/Rot/Grün/Blau Strg+1–4 exklusiv checkable,
  Einpassen Letterbox/Pillarbox Strg+L) und Menü **„Funktionen“** (An/Aus:
  Autostretch Strg+A, Histogramm Strg+H, Clipping Strg+C, Sterne-Detection
  Strg+Shift+S, Pixelanzeige Strg+P); Menü/Shortcut persistiert wie bisher,
  Toolbar-Button bleibt entkoppelt (User-Entscheid 2026-12-19);
  Unit-Test phase9Ag2MenuEntries; CTest 7/7 grün
- Phase 9 AG2 (User-Entscheid 2026-12-19): Shortcut-Hinweis im Menü **grau**
  (QProxyStyle nur auf den Menü-Widgets, nur Shortcut-Text grau — App-Stil bleibt
  plattform-nativ); An/Aus-Toggles statt unter „Funktionen“ direkt an den
  Einstellungs-Zeilen (Strg+A → Einstellungen → Stretch; Strg+H/C/P → Sektionen
  in Einstellungen → Overlay; neue Sektion „Sterne“ mit Strg+Shift+S);
  User-Entscheid 2026-12-19: keine weiteren Shortcutkeys unter Einstellungen
  (Untermenüs sowie Sprachwahl/Werkzeugleiste/Tastaturkurzbefehle ohne Taste,
  „linked“ ohne Shortcut); sichtbarer grauer Shortcut-Hinweis auch in den
  Sektions-Zeilen — inline rechts direkt hinter der Funktions-Checkbox (graues
  Label im Row-Widget, da Qt bei QWidgetActions keinen Hinweis malt); CTest 7/7 grün
- Phase 9 AG2 Bugfix: GrayShortcutMenuStyle als static-Objekt crashte beim Exit
  (Zerstörung nach QApplication) — jetzt intentional geleakt (`new`); grauer
  Shortcut-Hinweis im Datei-Menü per Test deterministisch verifiziert (gemalt in
  Qt::gray = 160, rechtsbündig via CE_MenuItem-Tab-Split); Sektions-Zeilen: graues
  Label über beide Palettenrollen (Text + WindowText, foregroundRole=Text), HBox
  über volle Parent-Breite mit Checkbox links + Stretch + Hinweis rechts — per
  Pixel-Test verifiziert (Test rendert die Zeile als Top-Level); User-Entscheid
  2026-12-19: in Einstellungen → Stretch liegt „Link“ unterhalb von „auto“
  (vertikal); CTest 7/7 grün
- Phase 9 (User-Entscheid 2026-12-19): Umbenennungen — Checkbox „linked“ →
  **„Link“** (Einstellungen → Stretch) und Sektion „Sterne“ → **„Sternanalyse“**
  (Einstellungen → Overlay); inkl. Tests, .ts-Übersetzungen, README, Roadmap;
  CTest 7/7 grün

## 2026-12-19

- Phase 8 abgeschlossen (Release 0.8.0): Werkzeugleiste unten mit Toggle-Buttons
  (A/H/●/★), zentriertem Bildwechsel < / > (Wrap-Around), Werkzeugmenü (🖌,
  Platzhalter) und Pixelanzeige rechts; Persistierungsregel für Toggles
  (User-Entscheid 2026-12-19); CTest 7/7 grün
  (feature/2026-12-19-phase8-toolbar)

## 2026-12-19

- Phase 8 (Werkzeugleiste, Branch feature/2026-12-19-phase8-toolbar): AG1
  Werkzeugleisten-Grundgerüst (Toggle-Gruppe A/H/●/★ links, zentriert < >,
  ⚙ Werkzeugmenü, Pixelanzeige rechts); AG2 Toggle-Buttons mit Shortcuts
  Strg+A/H/C/Shift+S verknüpft, Persistierungsregel (Button nicht persistiert,
  ändert nicht Menü-Checkbox — User-Entscheid 2026-12-19); AG3 Bildwechsel
  < / > mit Wrap-Around im Arbeitsverzeichnis; AG5 Unit-Tests toolBarToggles +
  toolBarImageNavigation; CTest 7/7 grün

## 2026-12-18

- Specs (User-Entscheid 2026-12-18): **Phasen umstrukturiert** in
  `specs/roadmap.md` — neue **Phase 10 Sternenerkennung** (Peak-Detection +
  Vermessung FWHM/HFR/Elongation/Roundness/SNR/Helligkeitsverteilung an
  linearen und gestreckten Bildern), **Phase 11 Tilt** (direkt im Anschluss,
  nutzt Sternenerkennung), Phase 12/13 getauscht (Sättigung / Synchronbetrieb),
  alle weiteren +1 (Curves 14, GHS 15, Arc-Sinus 16, Platesolve 17);
  Menü-Verdrahtung als eigene **Phase 9**; Toolbar-Button Sterne-Detection
  (Phase 8) verweist auf Phase 10; Querverweise in roadmap.md, tech-stack.md,
  README.md und Phasen-Specs 1–7 konsistent angepasst
- Specs (User-Entscheid 2026-12-18): **Backlog-Regel** eingeführt
  (roadmap.md Querschnitt + `## Backlog` am Ende); erster Backlog-Eintrag:
  Bildbearbeitung Ausschneiden (Crop)
- Specs (User-Entscheid 2026-12-18): Phase 8 verschlankt — Werkzeugleiste
  konkret spezifiziert (Toggle-Buttons A/H/Clipping/Sterne ohne Persistierung,
  zentrierte Bildwechsel-Buttons, Werkzeugmenü-Button, Pixelanzeige rechts);
  Shortcuts ergänzt: Clipping **Strg+C**, Sterne-Detection **Strg+Shift+S**,
  Datei-Menü **Strg+O / Strg+S / Strg+Alt+S** (Speichern unter zuvor
  Strg+Shift+S); historische User-Entscheide als „historisch, überholt"
  markiert

## 2026-12-18

- Specs (User-Entscheid 2026-12-18): **Phase 8 umbenannt** in
  „Oberfläche und Werkzeugleiste" (zuvor „Oberfläche und Abschluss") —
  `specs/roadmap.md` (Überschrift + Entscheid-Vermerk) und
  `specs/tech-stack.md` angepasst

## 2026-12-18

- Specs (User-Entscheid 2026-12-18): Phase 8 in `specs/roadmap.md` neu
  sortiert — ✅ bereits erledigte Anforderungen zuerst (sortiert nach
  Erledigungsphase: 1, 2, 4, 6, 6/7, Querschnitt), darunter das ⚠️ offene
  Delta (Menü-Shortcut-Hinweise, Werkzeugleiste, Sprach-/Tastatur-Menüs,
  Sättigungs-Menüeintrag, Abschlussprüfung). Keine Implementierungs-Änderung

## 2026-12-18

- Specs (User-Entscheid 2026-12-18): **Statusprüfung Phase 8** in
  `specs/roadmap.md` — bereits in Phase 1–7 erledigte Anforderungen (Layout,
  Datei-Menü, Histogrammtransformation, Stretch/Overlay-Menüs, Hilfe→Über,
  Fenstergrößen-Persistenz, Fehlerbehandlung) bleiben in Phase 8 stehen und
  sind mit „✅ bereits umgesetzt (Phase X)" markiert; offen markiert (⚠️):
  Werkzeugleiste bestücken, Shortcut-Hinweise im Menü, Einstellungen→
  Sprache/Werkzeugleiste/Tastaturkurzbefehle, Abschluss-Gesamtprüfung.
  Keine Implementierungs-Änderung

## 2026-12-18

- Specs (User-Entscheid 2026-12-18): **Phase 8 und Phase 9 vertauscht** —
  „Oberfläche und Abschluss" ist jetzt **Phase 8**, „Synchronbetrieb
  mehrerer Instanzen" jetzt **Phase 9**. Nur Dokument-Reihenfolge in
  `specs/roadmap.md` (Abschnitte getauscht, Entscheid vermerkt) und
  Querverweise in README.md, tech-stack.md sowie den Phase-3/4/6-Specs
  angepasst; keine Implementierungs-Änderung

## 2026-12-18

- Phase 7 Änderung (User-Entscheid 2026-12-18): Shortcut der Pixelanzeige von
  **Strg+M auf Strg+P** (Strg+P war mit Einpassen belegt; Einpassen
  Letterbox/Pillarbox wechselt auf **Strg+L**); Pixelwerte R/G/B werden rechts
  in der Werkzeugleiste **übereinander in drei Zeilen mit 8 pt** Schrift
  angezeigt (zuvor nebeneinander in einer Zeile); README-Shortcut-Tabelle,
  roadmap.md, Phase-7-Specs, CLASS-DIAGRAM.md und Tests angepasst

## 2026-12-18

- Phase 7 (Release 0.7.0) **„Pixelanzeige (Messen)“** umgesetzt: `ImageView`
  meldet per Signal `pixelHovered(imagePos, r, g, b)` die relativen RGB-Werte
  (0,000–1,000) des Bildpunkts unter dem Mauszeiger (`pixelValueAt`,
  Widget-Koordinaten / m_scale, Graustufen R=G=B, Wert/65535);
  Anzeige als Label rechts in der Werkzeugleiste
  („R 0,123  G 0,456  B 0,789“, 3 Nachkommastellen, außerhalb des Bildes
  leer; seit 2026-12-18 übereinander in 3 Zeilen, 8 pt); an/aus über
  Checkbox **„Pixel“** in Einstellungen → Overlay →
  Sektion „Messen“ (Default **an**, persistiert `overlay/pixelValuesVisible`)
  und Shortcut Strg+P (zuvor Strg+M); reine Anzeige, setzt kein Dirty-Flag; Version 0.7.0;
  CTest 7/7 grün (Test pixelValuesOverlay)
- User-Entscheid 2026-12-18 (Phase 7): Checkbox in der Sektion „Messen“ heißt
  **„Pixel“** (statt „an/aus“), Default **an** (statt aus)

## 2026-12-18

- Specs: neue **Phase 7 (Release 0.7.0) „Pixelanzeige (Messen)“** eingefügt
  (R/G/B-Werte 0,000–1,000 beim Überfahren, rechts in der Werkzeugleiste,
  Checkbox Einstellungen → Overlay → Messen, Default aus, Shortcut Strg+P seit 2026-12-18, zuvor Strg+M);
  alle Phasen ab alt Phase 7 um eine Nummer verschoben (alt 7→8 … alt 14→15);
  Querverweise in roadmap.md und allen Specs konsistent angepasst;
  neues Spec-Verzeichnis `specs/2026-12-18-phase7-pixelanzeige/`

## 2026-12-18

- Histogramm: Option **16-Bit-Histogramm (65536 Bins)** ergänzt (Phase 5
  wiedereröffnet, User-Entscheid 2026-12-18) — Checkbox „16Bit" unter
  Einstellungen → Overlay → Histogramm (Default aus = 256 Bins, persistiert
  `overlay/histogram16Bit`); gilt für Histogramm-Leiste und MTF-Funktionsfenster;
  HistogramWidget binanzahl-agnostisch; Tests binning16Bit65536Bins,
  widgetAccepts16BitData, histogram16BitOption
- Histogramm: optionaler **Kammfilter** (D-Medianfilter, Fenster 3 als
  `kCombFilterWindow`, nur Anzeige — Tooltip bleibt Rohwert) per Checkbox
  „Kammfilter" unter Einstellungen → Overlay → Histogramm (Default aus,
  persistiert `overlay/histogramCombFilter`); gilt für Histogramm-Leiste und
  MTF-Funktionsfenster; Tests medianFilter3SmoothsComb, widgetCombFilterDisplayOnly,
  histogramCombFilterOption
- Histogramm-Tooltip: zeigt statt des einzelnen Roh-Bins die gepoolte
  Monitorpixel-Spalte (Summe + Helligkeitsbereich) — konsistent zur Anzeige
  (2026-12-18; vorher „0“ im unteren Bereich trotz hoher gezeichneter Spalte)
- Histogramm: Kammfilter (Median 3) wirkt erst NACH dem Summen-Pooling auf die
  Pixelspalten, nicht auf die 65536 Roh-Bins (dort würde der Filter den Berg
  auslöschen; gemessen: Summe 25,2 Mio. → 35k auf Roh-Bins vs. Peak erhalten
  nach Pooling), 2026-12-18
- Histogramm-Zeichnung: Summen-Pooling auf die Pixelbreite des Widgets (2026-12-18) —
  bei 65536 Bins werden die Bins pro Pixelspalte summiert, statt alle Punkte zu
  zeichnen (Degeneration zur Fläche); Tooltip bleibt exakter Bin;
  Test widgetPools16BitToPixelWidth
- Phase 6 abgeschlossen (Release 0.6.0): alle AGs umgesetzt — Shortcut-Migration
  (Strg+1–4/P/A/H), Histogramm-Leiste, Pan, Zoom-Prozentanzeige, Clipping-Overlay
  (Auswertung am angezeigten Bild, Revidierung 2026-12-18); CTest 7/7 grün
  (feature/2026-12-13-phase6-overlays)

## 2026-12-17

- Autostretch: Schwarzpunkt Siril-kompatibel geändert — s = max(0, Median − 2,8·MADn)
  mit MADn = 1,4826·MAD (robuste Sigma am Median, wie Siril filters/mtf.c
  find_midtones_balance), nicht mehr Peak − 2,8σ über Bins ≤ Peak. Behebt das
  massenhafte falsche Schwarzpunkt-Clipping nach Autostretch und matcht die
  Siril-Referenz (Hügel startet bei ~3000 statt ~11300)
  (konzept/MTF-Transformation.md §6 korrigiert; specs ergänzt)
- Clipping-Overlay wertet wieder am **angezeigten** (ggf. gestreckten) Bild aus —
  Revidierung 2026-12-18 (User-Entscheid): Clipping soll manuelles MTF-Stretching
  unterstützen und ist auch beim Autostretch sinnvoll; setPristineImage bleibt als
  optionale Schnittstelle ohne Clipping-Nutzung stehen
- Doku (mission.md Kernprinzip 5, Phase-4-requirements 16-Bit-Pipeline,
  konzepte/MTF-Transformation.md §2.4): Hinweis ergänzt, dass iteratives Strecken auf
  16-Bit-Ganzzahlen Qualitätsverluste durch die Auflösungsbegrenzung kumuliert;
  Autostretch arbeitet deshalb immer auf dem Original
- Shortcut Histogramm-Leiste an/aus: F2 → **Strg+H** (User-Entscheid 2026-12-18;
  README-Shortcut-Tabelle, roadmap.md, Phase-6-plan AG1 aktualisiert)
- Bugfix FitsWriter (Fitswork-Kompatibilität): beim FITS-Speichern werden
  cfitsio-Pflichtkarten (SIMPLE/BITPIX/NAXIS*/EXTEND/BSCALE/BZERO/…) nicht mehr
  dupliziert und numerische Metadaten typgerecht als Zahl statt als String
  geschrieben; Regression-Test savedHeaderIsFitsConform

## 2026-12-17

- Phase 6 (Release 0.6.0): Analyse-Overlays — Shortcut-Migration Strg+1–4/Strg+P/Strg+A (AG1);
  Histogramm-Leiste zwischen Bild und Werkzeugleiste (AG2: an/aus, Log10, Höhe 40–480 px Default 120 px, Hintergrund = Viewport-Balkenfarbe, flach/nahtlos); Pan per linker Maustaste allein (AG3, globale Maus-Koordinaten gegen Ruckeln); Zoom-Prozentanzeige zentral 1 s (AG4: 100 % = 1 Bildpixel = 1 Monitorpixel); Clipping-Overlay blau/rot mit Schwellen in Einstellungen → Overlay → Clipping (AG5, persistiert); Zoom-Auswahl/Reset auf Strg + linke Maustaste (Änderung 2026-12-16); Einstellungen-Menü mit sichtbaren Sektionen + zentrierten Kurzüberschriften, Menü „Stretch" mit Sektion „Stretch" (auto/linked); Autostretch bleibt nach Abbrechen des MTF-Fensters aktiv (Bugfix); alle Einstellungsdaten QSettings-persistiert
  (feature/2026-12-13-phase6-overlays)

## 2026-12-13

- Phase 5 abgeschlossen (Release 0.5.0): alle Muss-Kriterien erfüllt, CTest
  7/7 grün, manuelle Endprüfung mit testdata/linear-rgb.fit bestanden
  (feature/2026-12-13-phase5-histogram)

## 2026-12-13

- MTF-Fenster: „1/10"-Checkbox links neben jedem s/m/h-Schieberegler verkleinert
  dessen Stellbereich auf 1/10 um den aktuellen Wert (feinere Einstellung);
  Test scaleCheckboxShrinksSliderWindow; Specs ergänzt

## 2026-12-13

- Histogramm: abgewählte Kanäle (Farb-Checkbox aus) werden dunkler dargestellt,
  nicht mehr ausgeblendet; Tooltip zeigt alle Kanäle; Specs ergänzt

## 2026-12-13

- Bugfix: Histogramm-Linienfarbe wird über das Kanal-Bit bestimmt (vorher Index
  der aktiven Liste — bei abgewähltem Kanal stimmte die Farbe nicht mehr);
  Regression-Test lineColorFollowsChannelBit

## 2026-12-13

- Bugfix: Histogramm im MTF-Fenster zeigte nach Checkbox-Wechsel kurz das alte
  Bild unter der neuen Kanalauswahl — Kanalmaske und Histogramm-Bild werden jetzt
  nur noch gemeinsam in setPreviewImage() aktualisiert (auch im Fehlerpfad);
  Regression-Test histogramFollowsChannelSelection

## 2026-12-13

- MTF-Fenster: Farbbuttons R/G/B als unbeschriftete Checkboxen in jeweiliger
  Kanal-Farbe (rot/grün/blau) ausgeführt

## 2026-12-13

- Realdaten-Tests (plan Phase 5 AG4): linear-r.fit als Mono (Graustufen-
  Fallback r==g==b==mono) und Kreuzcheck Kanalmaske R von linear-rgb.fit
  == linear-r.fit (tst_mtfstretch)

## 2026-12-13

- Kanalweise MTF (konzept §5): Farbbuttons R/G/B im MTF-Fenster (eine Steuerung
  für MTF-Kanäle + Histogramm-Anzeige, Voreinstellung alle drei); applyToImage
  mit Kanalmaske — nicht ausgewählte Kanäle bleiben bitgenau unverändert;
  Autostretch ungerkettet (estimateAuto liefert AutoParameters pro Kanal)

## 2026-12-13

- MTF-Fenster: Beschriftungen — „log10-Skala (nichtlinear)" → „nichtlinear",
  „s"/„m"/„h" → „Schwarzpunkt"/„Mitteltöne"/„Weißpunkt"

## 2026-12-13

- Histogramm im MTF-Fenster: Höhe = 1,5 × sizeHint des Widgets (50 % größer
  als die automatische Komponentengröße); HistogramWidget mit sizeHint 640x120

## 2026-12-13

- Histogramm laut aktualisierten Specs: Liniengraph statt Balken, RGB-Modus
  als drei Linien in Kanal-Farbe (Luminanz entfernt), Kanalwahl RGB/R/G/B
  (bei Monobildern keine Kanalwahl, Auswahlfeld leer), Hover-Tooltip mit
  Y-Rohwert an der Maus-X-Position; Label „RGB (drei Linien)" → „RGB"

## 2026-12-13

- Phase 5 (Release 0.5.0): Histogramm-Komponente — `Histogram` (256 Bins, 16-Bit
  per >>8, Kanäle Mono/Luminanz/R/G/B, log10-Skala) und wiederverwendbares
  `HistogramWidget` (linear/log10, Overlay-Modus, Streckkurve + s/h-Marker);
  erste Einbindung im MTF-Funktionsfenster oberhalb der Schieberegler mit
  Histogramm des Preview-Bildes; Unit-Tests tst_histogram
  (feature/2026-12-13-phase5-histogram)

## 2026-12-13

- Phase 4 abgeschlossen (Release 0.4.0): alle Muss-Kriterien erfüllt, CTest
  6/6 grün, manuelle Endprüfung mit testdata/linear-rgb.fit bestanden
  (feature/2026-12-13-phase4-stretch-mtf)

## 2026-12-13

- Busy-Cursor auch beim Autostretch-Schalten (Prozessieren, Querschnitt roadmap.md)

## 2026-12-13

- 16-Bit-Pipeline auf alle >8-Bit-Formate erweitert: XISF (UInt16 direkt,
  Float32 clamp01×65535, UInt8 ×257), TIFF (bps 8 ×257, bps 16 direkt,
  32-bit-float clamp01×65535), ARW (libraw output_bps=16 → RGBX64/Grayscale16);
  XISF-/TIFF-Writer schreiben verlustfrei 16 Bit (UInt16 / TIFF bps=16);
  Roundtrip-Test vergleicht TIFF/XISF auf 16-Bit-Ebene

## 2026-12-13

- Fix 16-Bit-Pipeline: float-FITS (BITPIX -32/-64) wird mit scale 65535 und
  Clamp auf [0,1] geladen — gestreckte float-Bilder werden nicht mehr schwarz
  (Regression-Test floatFitsRoundtripNotBlack)

## 2026-12-13

- 16-Bit-Pipeline: ImageDocument hält RGBX64/Grayscale16, FITS über volle
  BITPIX-Range linear (kein 8-Bit-min-max-Crush), MTF in double auf 16 Bit —
  Siril-Parität bei der MTF (dunkler Hintergrund anhebbar); nur Monitor und
  8-Bit-Zielformate quantisieren (Kernprinzip 5)

## 2026-12-13

- Phase 4 (Release 0.4.0): Stretch-Funktionen — MTF-Histogrammtransformation
  (manuell via Funktionen → Transformation → Histogrammtransformation mit
  Live-Vorschau, OK/Abbrechen; Autostretch perzentil-basiert ohne Dirty-Flag),
  Dirty-Flag-Tracking ab Phase 4 aktiv
  (feature/2026-12-13-phase4-stretch-mtf)
- Konzept korrigiert: konzepte/MTF-Transformation.md §3/§4 stetige MTF
  (Shadow-/Highlight-Clip, bijektiver mittlerer Zweig), §2.1 um s<m<h ergänzt

## 2026-12-12

- Phase 3 abgeschlossen (Release 0.3.0): Anzeige — alle AGs und
  Muss-Kriterien erfüllt, manuelle Endprüfung bestanden
  (feature/2026-12-12-phase3-display)

## 2026-12-12

- Phase 3 (Release 0.3.0): Anzeige — gleichachsige Skalierung, Zentrierung mit
  achsenbezogenen Scrollbalken (QScrollArea), Letterbox/Pillarbox, Zoom
  mauszeiger-zentriert (Mausrad, Rechteckauswahl, Reset), Kanalwahl RGB/R/G/B
  (provisorisch per Tastaturkurzbefehl); Unit-Tests tst_imageview
  (feature/2026-12-12-phase3-display)

## 2026-12-11

- Constitution: Anforderung Programm-Icon ergänzen (tech-stack.md GUI, roadmap.md Querschnitt) (455abd4)

## 2026-12-11

- CHANGELOG.md aktualisieren (e68b16f)

## 2026-12-11

- Programm-Icon einbinden (resources/icon.svg + PNG-Größen + ICO/ICNS) (5d06494)

## 2026-12-11

- CHANGELOG.md aktualisieren (3ecf3e2)

## 2026-12-11

- HEIF-Load beschleunigen: ffmpeg-Decoder-Plugin bevorzugen (Fallback libde265) (4fa4a6b)

## 2026-12-11

- CHANGELOG.md aktualisieren (859423d)

## 2026-12-11

- architecture.md aus der Constitution entfernen; Schnittstellen- und Modul-Tabellen nach tech-stack.md § Architektur migriert (0947ecb)

## 2026-12-11

- CHANGELOG.md aktualisieren (b04ddbd)

## 2026-12-11

- Qt-Standard-Buttons (OK/Abbrechen/Ja/Nein) in gewählter UI-Sprache lokalisieren (6a925ad)

## 2026-12-11

- CHANGELOG.md aktualisieren (6c05706)

## 2026-12-11

- Specs: Dialoge samt Text, Buttons und Fehlermeldungen in der gewählten UI-Sprache (b084469)

## 2026-12-11

- CHANGELOG.md aktualisieren (88bba45)

## 2026-12-11

- Fix: XISF-Writer Attachment-Offset um 16 Bytes korrigiert (X-Verschiebung) (1a86eb5)

## 2026-12-11

- CHANGELOG.md aktualisieren (55783d6)

## 2026-12-11

- Phase 2 (Release 0.2.0) umsetzen: Einlesen und Speichern aller Formate (81b3266)

## 2026-12-11

- Phase 2 validation.md: Testdaten-Details korrigieren (PNG 6093x4096 RGBA, ARW Sony ILCE-6100) (94a6e8f)
- Phase-2-Abhängigkeiten in Phase-0-Umgebung aufnehmen (libtiff, libheif, libraw) (12231dc)
- Phase 2: HEIF-Testbild ergänzen (testdata/streched-rgb-8i.heif) (f0c0b2a)
- Spec-Konsistenz Phase 0-2: BMP in allen Formatlisten ergänzen (7fda8ee)
- BMP als 8. Format in die Specs aufnehmen (c5ba477)
- Specs: Dateimodus wieder auf 644 setzen (Artefakt des Umgebungs-Resets) (37838d8)
- Phase 2: Testbilder aus testdata/ den Formaten zuordnen und in validation.md dokumentieren (256211a)
- Phase 2: Scope-Entscheidungen bestätigt (alle 7 Formate sofort, Bibliotheken wie vorgeschlagen, Testdateien vom Product Owner) (eb45f66)
- Phase 2 (Einlesen und Speichern): Spec-Verzeichnis mit plan/requirements/validation (554f7f8)
- CHANGELOG.md nach Changelog-Skript aktualisieren (1cd6880)

## 2026-12-11

- Changelog-Skript scripts/update_changelog.sh + initiales CHANGELOG.md (76eae27)

## 2026-12-08

- Initial commit (15014d3)

## 2026-12-02

- first commit (ce835e4)

