# Requirements — Phase 11: Manipulationshistorie

**Kontext:** roadmap.md „Phase 11 — Manipulationshistorie" (User-Entscheid
2026-12-27). Architektur-Entscheid: mission.md **Kernprinzip 7**. Technische
Rahmenbedingungen: tech-stack.md (Architektur, interne Schnittstellen,
Test/Validierung).

## Scope

Eine Änderungshistorie (chronologische Liste klassifizierter Manipulationen
mit Parametern) wird pro geladenem Bild geführt. Das bearbeitete Bild in
`m_current` muss jederzeit **deterministisch** aus dem Originalbild +
gespeicherter Historie rekonstruierbar sein.

## Architektur-Entscheid (Kernprinzip 7, mission.md)

- `m_current` (`std::unique_ptr<ImageDocument>`): aktuelles Bild; bestätigte
  Manipulationen (Funktionsfenster verlassen mit „OK" oder „Anwenden") werden
  auf dieses Objekt angewendet.
- `m_Process` (`std::unique_ptr<ImageDocument>`): Bild **während** einer
  Manipulation (z. B. Schieberegler Mittelton bei MTF); wird währenddessen im
  Bild-Fenster angezeigt.
- `m_original`: **von `ImageDocument` abgeleitete Klasse** (z. B.
  `OriginalDocument`), speichert das Originalbild (eingelesene Datei) +
  chronologische Liste der klassifizierten Manipulationen (Typ + Parameter:
  Streckung, Sättigung, Crop etc.).
- **Deterministisches Replay:** Anwendung der gespeicherten Manipulationen auf
  das Originalbild erzeugt `m_current` — inkl. derselben Quantisierung pro
  Schritt wie im Live-Pfad (16-Bit-Pipeline quantisiert jede Streck-Ausgabe;
  siehe mission.md Kernprinzip 5, Präzisierung 2026-12-17).
- **Neues Bild laden → Historie wird gelöscht.**

## UI: Menü Funktionen → „Historie" (erster Eintrag)

- Anzeige aller Änderungen (Typ + Parameter), **umgekehrte Chronologie (jüngster
  Eintrag oben)**; Dialog breit genug für lesbare Infos, **max. 10 Zeilen sichtbar,
  erst danach Rollbalken** (User-Entscheid 2026-12-27).
- Auswahl eines Änderungsstands + Button **„Anwenden"**: `m_current` wird bis
  zu diesem Stand neu aus dem Original erzeugt; die jüngere Historie wird
  gelöscht **und der Dialog geschlossen** (User-Entscheid 2026-12-27).
- Button **„Schließen"** schließt das Menü/Dialog ohne Änderung.

## Autostretch (Kernprinzip 2 bleibt bestehen, User-Entscheid 2026-12-27, ergänzt 2026-12-27)

- Autostretch allein ist **nicht** Teil der Historie, wird nie mitgespeichert.
- **Ausnahme:** Wird bei eingeschaltetem Autostretch eine Transformation auf Basis
  des gestreckten Bildes angewendet (OK/Anwenden), wird Autostretch als eigener
  History-Eintrag (Typ `Autostretch`, Auto-Parameter, verkettet-Flag) **vor** den
  Transformations-Einträgen aufgenommen.
- Replay: Autostretch-Eintrag wird auf das **Originalbild** angewendet (nie auf
  ein gestrecktes Zwischenprodukt).
- Anzeigezeit: Autostretch wird auf `m_current` angewendet (auch wenn bereits
  gestreckt); **Autostretch AUS stellt den letzten History-Stand wieder her**
  (`m_original->replay()`), nicht das rohe Original (User-Entscheid 2026-12-27).

## Out of Scope

- Keine neuen Manipulationsarten (Sättigung, Crop etc. kommen in späteren
  Phasen und werden dann als History-Einträge klassifiziert).
- Kein Persistieren der Historie in der Bilddatei (History ist pro Sitzung;
  Speichern schreibt das Ergebnisbild, Kernprinzip 1).

## User-Entscheide 2026-12-27 (Features/AGs)

- **Scope:** Die Historie erfasst **alle Funktionen, bei denen Bilddaten
  manipuliert werden — bereits umgesetzte und zukünftige** (heute: MTF/
  Autostretch-Pfad; künftig: Sättigung, Crop, Rotation, Spiegeln,
  Pixelmathematik, Curves, GHS, Arc-Sinus etc.). Die Klassifikation
  (`Manipulation`-Typ + Parameter) muss therefore alle jetzigen und zukünftigen
  Manipulationsarten abbilden können (erweiterbares Enum/Registry).
- **Anzeige während Manipulation (AG4) wird in Phase 11 umgesetzt:** während eines
  Funktionsfensters (z. B. MTF) zeigt das Bild-Fenster `m_Process`, nicht
  `m_current`.
