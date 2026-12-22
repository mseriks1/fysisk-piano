#!/usr/bin/env python3
"""Find an existing JUCE source tree on this Mac. Never downloads anything."""
from pathlib import Path
import os, sys

home = Path.home()
base = Path(sys.argv[1]).expanduser() if len(sys.argv) > 1 else home / 'Documents/FysiskPiano'
paths = []
for env in ('FYSISKPIANO_JUCE_DIR', 'EVENLEVEL_JUCE_DIR', 'JUCE_SOURCE_DIR', 'JUCE_DIR'):
    if os.environ.get(env):
        paths.append(Path(os.environ[env]).expanduser())
# FysiskPiano's own folders, EVEN LEVEL's JUCE, the other ARTINOD plugins' JUCE, TUNORA's JUCE, AmpForge's JUCE, then common places, then the ARTINOD setup if it exists
for root in (base / 'Dependencies', base, home / 'Documents/EvenLevel/Dependencies', home / 'Documents/EvenLevel', home / 'Documents/VocalMatch/Dependencies', home / 'Documents/VocalMatch', home / 'Documents/VocalHarmony/Dependencies', home / 'Documents/VocalHarmony', home / 'Documents/ChoirHarmony/Dependencies', home / 'Documents/ChoirHarmony', home / 'Documents/TunoraStudio/Dependencies', home / 'Documents/TunoraStudio', home / 'Documents/Tunora/Dependencies', home / 'Documents/Tunora', home / 'Documents/AmpForge/Dependencies', home / 'Documents/AmpForge', home / 'Documents/ARTINODE/DAW/Dependencies',
             home / 'Documents/ARTINODE/DAW', home / 'Documents', home / 'Developer', home):
    paths.append(root / 'JUCE')
    paths.extend(sorted(root.glob('JUCE-*'), reverse=True))

seen = set()
for p in paths:
    try:
        p = p.resolve()
    except OSError:
        continue
    if p in seen:
        continue
    seen.add(p)
    if (p / 'CMakeLists.txt').is_file() and (p / 'modules/juce_audio_processors').is_dir():
        print(str(p))
        raise SystemExit(0)

print('FEIL: Fant ingen JUCE-kildemappe (med CMakeLists.txt og modules/juce_audio_processors).\n'
      'Sett f.eks.:  export FYSISKPIANO_JUCE_DIR=/sti/til/JUCE   og kjør START.command på nytt.',
      file=sys.stderr)
raise SystemExit(2)
