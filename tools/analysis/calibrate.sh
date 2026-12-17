#!/bin/sh
# render model notes and print partial spectra next to real ones
cd "$(dirname "$0")/../.."
g++ -O2 -std=c++17 -o build/render tools/render.cpp engine/piano.cpp || exit 1
printf "0 param 8 0\n0 on 60 115\n8 off 60\n8.5 on 60 75\n16.5 off 60\n17 on 36 115\n25 off 36\n25.5 on 84 115\n33.5 off 84\n34 on 36 75\n42 off 36\n42.5 on 84 75\n50.5 off 84\n51 end\n" > /tmp/cmp.txt
./build/render /tmp/cmp.txt /tmp/cmp.wav 44100 >/dev/null
for spec in "261.6 0 8 ff.C4" "261.6 8.5 16.5 mf.C4" "65.4 17 25 ff.C2" "65.4 34 42 mf.C2" "1046.5 25.5 33.5 ff.C6" "1046.5 42.5 50.5 mf.C6"; do
  set -- $spec
  python3 -I tools/analysis/compare.py wav /tmp/cmp.wav $1 "MODEL $4" $2 $3 | sed -n '1,2p;9p'
  python3 -I tools/analysis/compare.py aiff ${REF:-/tmp/ref}/Piano.$4.aiff $1 "REAL  $4" | sed -n '1,2p;9p'
done
