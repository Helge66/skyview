# Lokaler post-commit Hook (Windows PowerShell): Patch-Version hochzaehlen.
# Optionaler lokaler Fallback — CI (.github/workflows/version-bump.yml) ist massgeblich.
# Installation: copy scripts\post-commit.ps1 .git\hooks\post-commit.ps1
$root = git rev-parse --show-toplevel
python3 "$root\scripts\sync_version.py" --bump-patch 2>$null
exit 0
