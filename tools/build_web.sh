#!/bin/sh
# Builds the WebAssembly engine and a single self-contained HTML page.
set -e
cd "$(dirname "$0")/.."
mkdir -p build dist
clang++ --target=wasm32 -O3 -std=c++17 -nostdlib -fno-exceptions -fno-rtti \
  -ffreestanding -DPIANO_FREESTANDING -msimd128 \
  -Wl,--no-entry -Wl,-z,stack-size=1048576 -Wl,--initial-memory=16777216 \
  -o build/piano.wasm engine/piano.cpp engine/wasm_api.cpp
python3 - <<'PY'
import base64
b64 = base64.b64encode(open('build/piano.wasm', 'rb').read()).decode()
html = open('web/template.html', encoding='utf-8').read().replace('__WASM_B64__', b64)
open('dist/fysisk-piano.html', 'w', encoding='utf-8').write(html)
print('dist/fysisk-piano.html', len(html), 'bytes')
PY
