#!/bin/bash
# FysiskPiano — bygg, pakk, verifiser og installer AU + VST3 (kun for din bruker).
# Dobbeltklikk denne filen på Mac. Installasjonen skjer først etter at du skriver INSTALLER.
set -Eeuo pipefail
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
HERE="$(cd "$(dirname "$0")" && pwd -P)"
VERSION="$(python3 -c "import re,sys;print(re.search(r\"VERSION = '([0-9.]+)'\",open(sys.argv[1]).read()).group(1))" "$HERE/tools/fysiskpiano_id.py")"
BASE="$HOME/Documents/FysiskPiano"
DEST="$BASE/Project/FysiskPiano-$VERSION"
BUILD="$BASE/Builds/.build-FysiskPiano-$VERSION"
OUT="$BASE/Builds/FysiskPiano-$VERSION-BUILT.zip"
LOG="$BASE/Builds/FysiskPiano-$VERSION.log"
mkdir -p "$BASE/Builds"
exec > >(tee "$LOG") 2>&1
STAGE="preflight"
finish(){ local status=$?; trap - EXIT; echo "Logg: $LOG"; if ((status)); then echo "STOPP: kode $status i steg: $STAGE. Se første relevante feil i loggen."; fi; if [[ -t 0 ]]; then read -r -p 'Trykk Enter for å lukke Terminal ... ' _ || true; fi; exit "$status"; }
trap finish EXIT

[[ "$(uname -s)" == Darwin ]] || { echo 'Krever macOS'; exit 1; }
for t in python3 cmake ninja clang++ ditto codesign auval; do
  command -v "$t" >/dev/null || { echo "Mangler verktøy: $t  (cmake/ninja: brew install cmake ninja;  clang++/codesign: xcode-select --install)"; exit 1; }
done
python3 "$HERE/tools/verify-source-version.py" "$HERE"
JUCE="$(python3 "$HERE/tools/find-local-juce.py" "$BASE")"
echo "Lokal JUCE: $JUCE"

STAGE="Prepare source"; echo "=== $STAGE ==="
[[ ! -L "$BUILD" && ! -L "$DEST" ]] || { echo 'Build/source path is symlink'; exit 1; }
mkdir -p "$DEST"
if [[ "$HERE" != "$DEST" ]]; then
  for part in CMakeLists.txt Source Tests Core tools README.md; do
    [[ -e "$HERE/$part" ]] && ditto "$HERE/$part" "$DEST/$part"
  done
  # kjørt rett fra git-repoet: pianomotoren ligger i ../engine
  if [[ ! -e "$HERE/Core/engine/piano.cpp" && -e "$HERE/../engine/piano.cpp" ]]; then
    mkdir -p "$DEST/Core"
    ditto "$HERE/../engine" "$DEST/Core/engine"
  fi
fi
find "$DEST" -type f -exec touch {} +
rm -rf "$BUILD"

STAGE="CMake configure"; echo "=== $STAGE ==="
cmake -S "$DEST" -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DJUCE_PATH="$JUCE" -DFYSISKPIANO_COPY_AFTER_BUILD=OFF \
  -DCMAKE_OSX_ARCHITECTURES="$(uname -m)" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0

STAGE="AU/VST3 build"; echo "=== $STAGE ==="
cmake --build "$BUILD" --target FysiskPiano_AU FysiskPiano_VST3 --parallel 4

STAGE="Packaging"; echo "=== $STAGE ==="
python3 "$DEST/tools/package-built-bundles.py" "$BUILD" "$OUT"
python3 "$DEST/tools/verify-built-package.py" "$OUT"

STAGE="Installation and AU validation"; echo "=== $STAGE ==="
python3 "$DEST/tools/install-and-auval.py" "$OUT"
