#!/bin/sh
# Packs the plugin source (plugin/ + the engine as Core/engine) into dist/FysiskPiano-<version>.zip
set -e
cd "$(dirname "$0")/.."
VERSION=$(python3 -c "import re;print(re.search(r\"VERSION = '([0-9.]+)'\",open('plugin/tools/fysiskpiano_id.py').read()).group(1))")
TMP=$(mktemp -d)
mkdir -p "$TMP/FysiskPiano/Core/engine" dist
cp -R plugin/CMakeLists.txt plugin/START.command plugin/README.md plugin/FYSISK-PIANO-handoff.md \
      plugin/Source plugin/Tests plugin/tools "$TMP/FysiskPiano/"
cp engine/piano.cpp engine/piano.h engine/pmath.h engine/upright_spec.inc "$TMP/FysiskPiano/Core/engine/"
find "$TMP" -name '__pycache__' -prune -exec rm -rf {} +
chmod +x "$TMP/FysiskPiano/START.command"
rm -f "dist/FysiskPiano-$VERSION.zip"
(cd "$TMP" && zip -qr -X "$OLDPWD/dist/FysiskPiano-$VERSION.zip" FysiskPiano)
rm -rf "$TMP"
echo "dist/FysiskPiano-$VERSION.zip"
