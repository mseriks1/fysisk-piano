#!/usr/bin/env python3
"""Stop early if the source folder is not the FysiskPiano version this installer expects."""
from pathlib import Path
import importlib.util, re, sys

here = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location('fysiskpiano_id', here / 'fysiskpiano_id.py')
ident = importlib.util.module_from_spec(spec); spec.loader.exec_module(ident)

root = Path(sys.argv[1]).resolve()
cm = (root / 'CMakeLists.txt').read_text()
m = re.search(r'project\(\s*FysiskPiano\s+VERSION\s+([0-9.]+)', cm)
ok = (m and m.group(1) == ident.VERSION
      and f'PLUGIN_CODE {ident.AU_SUBTYPE}' in cm
      and f'PLUGIN_MANUFACTURER_CODE {ident.AU_MANUFACTURER}' in cm
      and f'BUNDLE_ID {ident.BUNDLE_ID}' in cm)
if not ok:
    print(f'FEIL: CMakeLists.txt stemmer ikke med FysiskPiano {ident.VERSION} / {ident.BUNDLE_ID}.', file=sys.stderr)
    sys.exit(1)
print(f'Kildeversjon OK: FysiskPiano {ident.VERSION}')
