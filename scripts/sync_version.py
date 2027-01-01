#!/usr/bin/env python3
"""Synchronisiert die Versionsnummer aus der VERSION-Datei in alle Dokumente.

Plattformübergreifend (Linux/macOS/Windows, nur Python 3 noetig).
Aufruf: python3 scripts/sync_version.py [--bump-patch | --bump-minor]
  (ohne Argument: nur synchronisieren, kein Hochzaehlen)
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VERSION_FILE = ROOT / "VERSION"
MANUAL = ROOT / "manual.md"


def read_version() -> str:
    return VERSION_FILE.read_text(encoding="utf-8").strip()


def write_version(v: str) -> None:
    VERSION_FILE.write_text(v + "\n", encoding="utf-8")


def bump(v: str, minor: bool = False) -> str:
    major, min_, patch = (int(x) for x in v.split("."))
    if minor:
        return f"{major}.{min_ + 1}.0"
    return f"{major}.{min_}.{patch + 1}"


def sync_manual(v: str) -> None:
    text = MANUAL.read_text(encoding="utf-8")
    text = text.replace("{{VERSION}}", v)
    # Vorherige konkrete Version in der Ueberschrift ersetzen
    text = re.sub(
        r"\*\*aktuelle Version von skyview: [0-9]+\.[0-9]+\.[0-9]+\*\*",
        f"**aktuelle Version von skyview: {v}**",
        text,
    )
    MANUAL.write_text(text, encoding="utf-8")


def main() -> int:
    v = read_version()
    if "--bump-patch" in sys.argv:
        v = bump(v)
        write_version(v)
    elif "--bump-minor" in sys.argv:
        v = bump(v, minor=True)
        write_version(v)
    sync_manual(v)
    print(f"Version synchronisiert: {v}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
