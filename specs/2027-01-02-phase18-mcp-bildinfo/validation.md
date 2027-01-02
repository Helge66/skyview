# Phase 18 — MCP + Bildinfo: Validation (Erfolgsprüfung)

**Branch:** `feature/2027-01-02-phase18-mcp-bildinfo`
**Referenzen:** roadmap.md Phase 18, mission.md, tech-stack.md („Test und
Validierung"), Phase-16/17-Validations als Vorlage.

## Automatisierte Prüfungen (CI + lokal, alle drei Plattformen)

1. **Build grün:** CMake konfigurieren, Build fehlerfrei (Linux, Windows, macOS).
2. **CTest 100 % PASS:** alle Unit-Tests (Qt Test) bestanden, inkl. neuer
   Tests für AG1–AG7.
3. **QSettings-Sperre (MCP):** Unit-Test — nach allen MCP-Tool-Aufrufen
   (inkl. `skyview_histogram_get`) QSettings-Snapshot unverändert
   (Kernprinzip 13, Phase 16/17).
3a. **Tooltip-Pooling-Fix:** Unit-Test — bei 256 Bins und breitem Widget
   (cols > m_bins) zeigt `hoverTextAt` den korrekten Bin-Wert (nicht 0);
   bei 65536 Bins Spaltensumme korrekt.
3b. **Kammfilter-Dropdown:** Unit-Test — Dropdown-Werte kein/Median 3/
   Median 7 persistiert (`overlay/histogramCombFilter`); Median 7 glättet
   Kamm-Periode ≤ 6; Rohdaten (Data8/Data16) unverändert (Kernprinzip 8).
4. ** Histogramm-Tool:** Unit-Test gegen manuell berechnetes Histogramm
   (`testdata/linear-rgb-32f.fit`); 16 Bit = 65536 Bins, 8 Bit = 256 Bins;
   Kanalinfo korrekt (R/G/B bzw. Mono).
5. **Metadaten-Dialog:** Unit-Test — Zeitstempel, Dateigröße, Dateiname,
   Pfad korrekt; Header-Sektion mit Scrollbalken bei vielen Einträgen;
   nicht-modal (Hauptfenster bleibt bedienbar).
6. **Farbmodell:** Unit-Test — MONO/RGB/RGBA/CMYK/LAB/YCbCr korrekt erkannt
   und in Werkzeugleiste angezeigt; wechselt bei Bildwechsel.
7. **Shortcut-Migration:** Strg+Leertaste toggelt Markierung; Strg+M öffnet
   Metadaten; keine Doppelbelegung.
8. **stdio-Smoke-Test:** `initialize` → `serverInfo.name == "skyview"`;
   headless ohne DISPLAY.
9. **MCP-Rückfragen:** Dirty-Flag bei MCP-Tool → isError (kein GUI-Dialog);
   Root-Aufforderung im Headless-Modus unterdrückt.

## Manuelle Endprüfung (User)

1. Bild laden (FITS, 16 Bit) → Information → Metadaten (Strg+M) öffnet
   Dialog; Info-Sektion zeigt Zeitstempel/Größe; Header-Sektion zeigt
   FITS-Keywords mit Scrollbalken; Dialog nicht-modal.
2. Werkzeugleiste zeigt Farbmodell (z. B. „RGB") korrekt an; wechselt
   bei Mono-Bild auf „MONO".
3. MCP-Client (z. B. Mistral Desktop) ruft `skyview_histogram_get` mit
   `bits=16` und `bits=8` — Antwort enthält korrekte Bins pro Kanal.
4. Im Bilddateifenster: Strg+Leertaste toggelt Markierung des Dateinamens
   unter dem Marker.
5. `skyview --mcp` headless starten → stdio-Smoke-Test bestanden.

## Abnahme-Kriterien

- Alle AGs (AG1–AG8) umgesetzt und einzeln committbar.
- CTest 100 % grün auf allen drei Plattformen; CI grün.
- Version auf 0.18.0 gesetzt (VERSION-Datei + CMakeLists.txt).
- Doku aktuell: manual.md, konzepte/MCP-Server.md, CLASS-DIAGRAM.md.
- User-Endprüfung bestanden.
