#!/usr/bin/env bash
# update_changelog.sh — pflegt CHANGELOG.md im Projekt-Root.
#
# Verhalten:
#  - Existiert CHANGELOG.md noch nicht, wird die komplette Git-Historie
#    übernommen (Initialstand).
#  - Existiert die Datei, werden nur Commits eingetragen, deren Kurz-Hash
#    noch nicht im Changelog steht (idempotent — mehrfaches Ausführen vor dem
#    Mergen ist unschädlich).
#
# Format: Datums-Überschriften (## YYYY-MM-DD), neueste oben; darunter
# Aufzählungspunkte "- <Commit-Betreff> (<kurz-hash>)".
#
# Aufruf: scripts/update_changelog.sh   (im Repo, vor dem Mergen manuell)
set -euo pipefail

cd "$(git rev-parse --show-toplevel)"
CHANGELOG="CHANGELOG.md"

# Bereits dokumentierte Commits anhand der Hashes im Changelog erkennen.
declare -A documented=()
if [ -f "$CHANGELOG" ]; then
  while IFS= read -r h; do
    documented["$h"]=1
  done < <(grep -oE '\([0-9a-f]{7,40}\)' "$CHANGELOG" | tr -d '()' || true)
fi

# Commits nach Datum gruppieren (git log: neueste zuerst).
declare -A by_date=()
declare -a dates=()
while IFS=$'\t' read -r date hash subject; do
  [ -n "${documented[$hash]:-}" ] && continue
  if [ -z "${by_date[$date]:-}" ]; then
    dates+=("$date")
  fi
  by_date[$date]+="- ${subject} (${hash})"$'\n'
done < <(git log --date=short --format='%ad%x09%h%x09%s')

if [ "${#dates[@]}" -eq 0 ]; then
  echo "CHANGELOG.md ist aktuell — keine neuen Commits."
  exit 0
fi

# Datums-Abschnitte absteigend sortieren.
mapfile -t sorted_dates < <(printf '%s\n' "${dates[@]}" | sort -r)

TMP="$(mktemp)"
trap 'rm -f "$TMP" "$TMP.new"' EXIT

if [ ! -f "$CHANGELOG" ]; then
  printf '# Changelog\n\n' > "$TMP"
else
  cp "$CHANGELOG" "$TMP"
fi

# Neue Datums-Abschnitte direkt unter der ersten Zeile (Titel) einfügen.
{
  head -n 1 "$TMP"
  for d in "${sorted_dates[@]}"; do
    printf '\n## %s\n\n%s' "$d" "${by_date[$d]}"
  done
  tail -n +2 "$TMP"
} > "$TMP.new"
mv "$TMP.new" "$CHANGELOG"

echo "CHANGELOG.md aktualisiert: ${#dates[@]} Datum/Daten mit neuen Commits."
