#!/bin/sh
# Builds the WebAssembly engine and a single self-contained HTML page.
#   build_web.sh            the grand    -> dist/fysisk-piano.html
#   build_web.sh upright    the upright  -> dist/fysisk-upright.html
set -e
cd "$(dirname "$0")/.."
mkdir -p build dist
MODEL=${1:-grand}
DEFS=
[ "$MODEL" = upright ] && DEFS=-DPIANO_WEB_UPRIGHT
clang++ --target=wasm32 -O3 -std=c++17 -nostdlib -fno-exceptions -fno-rtti \
  -ffreestanding -DPIANO_FREESTANDING $DEFS -msimd128 \
  -Wl,--no-entry -Wl,-z,stack-size=1048576 -Wl,--initial-memory=16777216 \
  -o build/piano.wasm engine/piano.cpp engine/wasm_api.cpp
python3 - "$MODEL" <<'PY'
import base64, sys
b64 = base64.b64encode(open('build/piano.wasm', 'rb').read()).decode()
html = open('web/template.html', encoding='utf-8').read().replace('__WASM_B64__', b64)
out = 'dist/fysisk-piano.html'
if sys.argv[1] == 'upright':
    out = 'dist/fysisk-upright.html'
    for a, b in [
        ('<title>Fysisk piano – prototype</title>', '<title>Fysisk upright – prototype</title>'),
        ('content="A playable physically modelled piano in the browser.', 'content="A playable physically modelled upright piano in the browser.'),
        ('Dark grand-piano look', 'Dark look'),
        ('--felt:#d4213d', '--felt:#b4532f'),
        ('<h1>Fysisk piano</h1>', '<h1>Fysisk upright</h1>'),
        ('Prototype av lydmotoren.', 'Et opprettstående piano, modellert etter mål fra et ekte.'),
        ('id="pedU">Una corda<', 'id="pedU">Pianopedal<'),
        ('<span>Una corda (hold)</span>', '<span>Pianopedal (hold)</span>'),
        ('una corda = CC67', 'pianopedal = CC67'),
        ("{id:3,name:'Hammerhardhet'", "{id:33,name:'Filt (øvepedal)',min:0,max:1,step:.01,val:0},\n  {id:34,name:'Avstand til veggen',min:0,max:1,step:.01,val:.3},\n  {id:3,name:'Hammerhardhet'"),
        ("{id:8,name:'Rom',min:0,max:1,step:.01,val:.3}", "{id:8,name:'Rom',min:0,max:1,step:.01,val:.2}"),
        ("step:.01,val:.7,redesign:true}", "step:.01,val:.5,redesign:true}"),
        ("(nær–fjern)',min:0,max:1,step:.01,val:.6}", "(nær–fjern)',min:0,max:1,step:.01,val:.5}"),
    ]:
        assert html.count(a) == 1, a
        html = html.replace(a, b)
open(out, 'w', encoding='utf-8').write(html)
print(out, len(html), 'bytes')
PY
