# Phase 16 — MCP Server integration: Validation

**Branch:** `feature/2026-12-30-phase16-mcp-server`

## Automatisierte Prüfung (Pflicht, alle drei Plattformen: Linux, Windows, macOS)

- Build fehlerfrei (`cmake` + Build), CTest grün — lokal und in der CI.
- Unit-Tests (Qt Test) mit besonderem Gewicht:
  1. **QSettings-Sperre:** Snapshot aller QSettings vor/nach einer Folge von
     MCP-Tool-Aufrufen (alle Toggles, Kanalwahl, open/save) → unverändert.
  2. **Arbeitsverzeichnis-Regel:** `skyview_open_image`/`skyview_save_image_as`
     mit `../escape.fit`, `/abs/pfad.fit`, `C:\abs\fit` → Fehler „außerhalb des
     Arbeitsverzeichnisses"; relativer Pfad innerhalb des Arbeitsverzeichnisses → ok.
  3. **Kein Überschreiben:** `skyview_save_image_as` auf existierende Datei →
     Fehler; kein Tool-Pfad zu `MainWindow::save()` (Quelldatei unberührt).
  4. **Tools korrekt verdrahtet:** Toggle-Aufrufe ändern Toolbar/GUI-State
     (nicht-persistierend) und liefern korrekte Rückgabewerte; Kanalwahl RGB/R/G/B
     spiegelt sich in der Anzeige.
  5. **get_image:** Metadaten, Historie (bei `state=original`), PNG-Preview und
     raw-Daten korrekt; `m_Process` während laufender MTF-Sitzung lesbar.
  6. **stdio-Handshake:** `initialize` + `tools/list` liefern valide MCP-Antworten;
     bei Checkbox „aus" kein stdio-Verkehr. **Headless (2027-01-02):** `skyview --mcp`
     startet ohne DISPLAY (offscreen) und antwortet auf `initialize` mit
     `serverInfo.name == "skyview"`.

## Manuelle Endprüfung

1. skyview mit **Einstellungen → MCP → MCP Server = An** starten; MCP-Client
   (z. B. MCP Inspector oder VS Code Copilot Chat mit `.vscode/mcp.json` wie in
   `manual.md`) verbindet per stdio.
2. Bedienbeispiel aus `manual.md` durchspielen: Autostretch an, Kanal Rot,
   `skyview_get_image` original inkl. Historie/Metadaten; `skyview_open_image`
   auf ein Bild im Arbeitsverzeichnis; `skyview_save_image_as` in einen
   Unterordner des Arbeitsverzeichnisses.
3. Danach QSettings-Datei des Users vergleichen — unverändert (außer der
   MCP-An/Aus-Schalter selbst, sofern der User ihn in der GUI umgestellt hat).
4. Dirty-Rückfrage: bei ungespeicherten Manipulationen meldet `skyview_open_image`
   die GUI-Rückfrage (User bestätigt in der GUI, nicht die KI).
5. Alle drei Plattformen: Build + Start + ein Tool-Aufruf je Plattform manuell
   geprüft.

## Erfolgskriterium

Phase 16 ist abgeschlossen, wenn CI grün auf allen drei Plattformen, alle
Unit-Tests bestanden, die manuelle Endprüfung dokumentiert ok ist und Doku
(`manual.md`, `CLASS-DIAGRAM.md`, `konzepte/MCP-Server.md`, `CHANGELOG.md` 0.16.0)
konsistent zur Implementierung ist.
