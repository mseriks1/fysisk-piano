# FYSISK UPRIGHT 0.1.0 (ARTINOD)

Fysisk modellert opprettstående piano som instrument-plugin. Ingen samples: strengene, hammerne, demperne, resonansbunnen,
kassen og rommet regnes ut mens du spiller. AU og VST3 for Mac, og Standalone for rask prøving.

Den er en egen plugin ved siden av FYSISK PIANO (flygelet). Begge kan være installert samtidig.

## Identitet (endres aldri etter at økter er lagret)

| | |
|---|---|
| Produktnavn | FYSISK UPRIGHT (arbeidsnavn) |
| Versjon | 0.1.0 |
| AU | `aumu FyUp Artn` (instrument: MIDI inn, stereo ut) |
| Bundle | `no.artinod.fysiskupright` |
| Produsent | ARTINOD (`Artn`) |

## Bygge og installere på Mac

Dobbeltklikk `START.command`, akkurat som for FYSISK PIANO. Skriptet finner din lokale JUCE, bygger AU og VST3, og
installerer når du skriver `INSTALLER`. Alt havner i `~/Documents/FysiskUpright`, og loggen ligger i `Builds/`.

Finner det ikke JUCE, kjører du `export FYSISKUPRIGHT_JUCE_DIR=/sti/til/JUCE` og deretter START.command på nytt.

I Logic: Software Instrument → AU Instruments → ARTINOD → FYSISK UPRIGHT.

## Hva som er annerledes enn flygelet

| Del | Upright |
|---|---|
| Strenger | Kortere og stivere i bassen (omtrent 1,1 m mot 1,55 m). Viklede strenger helt opp til E3, og et tydelig hopp i stivhet mellom E3 og F3 der strengene bytter steg |
| Hammere | Lettere, og treffer strengen litt lenger fra enden i bassen |
| Resonansbunn | 1,39 × 0,91 m, med modene, tettheten og dempingen som er målt på en ekte upright. Over ca. 1,1 kHz fanges bølgene mellom ribbene |
| Bassteg | Står på en fjærende arm (apron), som slipper de lave overtonene bedre gjennom enn de høye |
| Kasse | Luften i øvre og nedre kammer og panelene klinger med. Tangentbunnen er en del av kassen, så mekanikken høres tydeligere |
| Vegg | Baksiden av bunnen stråler mot veggen, og refleksen farger klangen |
| Dempere | Presses på med fjær og stopper strengen litt tregere enn på et flygel. Ingen dempere over D#6 |
| Venstrepedal | Flytter hammerne nærmere strengene, så de treffer saktere. På et flygel treffer de færre strenger |

## Nye kontroller

| Kontroll | Hva den gjør |
|---|---|
| FELT | Øvepedalen: en filtstripe mellom hammer og streng. Lavt gir litt mykere lyd, høyt gir svært dempet og nær «felt piano»-lyd. 0 = av |
| WALL | Avstand til veggen bak pianoet, 5–120 cm. Standard 15 cm |
| SOFT PEDAL | Venstrepedalen holdes nede. Styres også av CC67 |
| UPRIGHT / STUDIO / FELT / LIVING ROOM / PUB / HALL | Startpunkter. De flytter knappene, og stemmingen beholdes |

De andre kontrollene (EQ med fire bånd, rom, sustain-polaritet, stemming og så videre) virker som i FYSISK PIANO.

## Målegrunnlag

Stivhet, stemming, anslagspunkt, utklingning, klangbalanse og dynamikk er stilt inn etter målinger på opptak av en 121 cm Yamaha DU1A:
BiVib – Audio-Tactile Piano Sample Library (Papetti, Avanzini og Fontana), doi:10.5281/zenodo.2573232, CC BY-NC-SA 4.0.
Bare måltall er brukt. Ingen lyd fra biblioteket ligger i pluginen.

Resonansbunnen følger Ege, Boutillon og Rébillat, «Vibroacoustics of the piano soundboard» (Journal of Sound and Vibration, 2013).

## Test uten lydkort

```sh
cmake -S . -B build -G Ninja -DJUCE_PATH=/sti/til/JUCE -DFYSISKUPRIGHT_BUILD_TESTS=ON -DFYSISKUPRIGHT_COPY_AFTER_BUILD=OFF
cmake --build build --target FysiskUprightOfflineTest
build/FysiskUprightOfflineTest_artefacts/Release/FysiskUprightOfflineTest out
```
