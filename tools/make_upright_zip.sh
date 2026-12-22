#!/bin/sh
# Packs the upright plugin into dist/FysiskUpright-<version>.zip. It is the same source as the grand
# plugin, with its own identity (name, plugin code, bundle id, folders) so both can be installed at once.
# Usage: make_upright_zip.sh [folder]   with a folder: leaves the unpacked source there and makes no zip
set -e
cd "$(dirname "$0")/.."
VERSION=$(cat plugin/upright/VERSION)
TMP=${1:-$(mktemp -d)}
R="$TMP/FysiskUpright"
rm -rf "$R"
mkdir -p "$R/Core/engine" dist
cp -R plugin/CMakeLists.txt plugin/START.command plugin/Source plugin/Tests plugin/tools "$R/"
cp plugin/upright/README.md "$R/README.md"
cp engine/piano.cpp engine/piano.h engine/pmath.h engine/upright_spec.inc "$R/Core/engine/"
find "$R" -name '__pycache__' -prune -exec rm -rf {} +
mv "$R/tools/fysiskpiano_id.py" "$R/tools/fysiskupright_id.py"
python3 - "$R" "$VERSION" <<'PY'
import re, sys
from pathlib import Path
root, version = Path(sys.argv[1]), sys.argv[2]
grand = re.search(r"VERSION = '([0-9.]+)'", (root / 'tools/fysiskupright_id.py').read_text()).group(1)
files = [root / 'CMakeLists.txt', root / 'START.command'] + [p for d in ('Source', 'Tests', 'tools') for p in (root / d).iterdir() if p.is_file()]
for p in files:
    s = p.read_text(encoding='utf-8')
    if p.name in ('CMakeLists.txt', 'fysiskupright_id.py'):
        s = s.replace(grand, version)
    for a, b in (('FysiskPiano', 'FysiskUpright'), ('FYSISK PIANO', 'FYSISK UPRIGHT'), ('fysiskpiano', 'fysiskupright'),
                 ('FYSISKPIANO', 'FYSISKUPRIGHT'), ('FyPn', 'FyUp')):
        s = s.replace(a, b)
    if p.name == 'CMakeLists.txt':
        a = 'target_compile_definitions(piano_engine PUBLIC PIANO_NO_ENV)'
        assert a in s
        s = s.replace(a, 'target_compile_definitions(piano_engine PUBLIC PIANO_NO_ENV FYSISK_UPRIGHT=1)')
    if p.name == 'find-local-juce.py':   # the grand's folder may hold the JUCE that is already in use
        a = "home / 'Documents/EvenLevel/Dependencies'"
        assert a in s
        s = s.replace(a, "home / 'Documents/FysiskPiano/Dependencies', home / 'Documents/FysiskPiano', " + a, 1)
        s = s.replace("'EVENLEVEL_JUCE_DIR'", "'FYSISKPIANO_JUCE_DIR', 'EVENLEVEL_JUCE_DIR'", 1)
    p.write_text(s, encoding='utf-8')
PY
chmod +x "$R/START.command"
python3 "$R/tools/verify-source-version.py" "$R"
find "$R" -name '__pycache__' -prune -exec rm -rf {} +
[ -n "$1" ] && { echo "$R"; exit 0; }
rm -f "dist/FysiskUpright-$VERSION.zip"
(cd "$TMP" && zip -qr -X "$OLDPWD/dist/FysiskUpright-$VERSION.zip" FysiskUpright)
rm -rf "$TMP"
echo "dist/FysiskUpright-$VERSION.zip"
