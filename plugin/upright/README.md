# FYSISK UPRIGHT 0.2.0 (ARTINOD)

Fysisk modellert opprettstående piano som instrument-plugin. Ingen samples: strengene, hammerne, demperne, resonansbunnen,
kassen og rommet regnes ut mens du spiller. AU og VST3 for Mac, og Standalone for rask prøving.

Den er en egen plugin ved siden av FYSISK PIANO (flygelet). Begge kan være installert samtidig.

## Identitet (endres aldri etter at økter er lagret)

| | |
|---|---|
| Produktnavn | FYSISK UPRIGHT (arbeidsnavn) |
| Versjon | 0.2.0 |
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
| CASE | Hvor mye treverket rundt bunnen klinger med. 0 = av, standard 1, opp til 2 |
| DISTANCE | Hvor langt fra pianoet du lytter, 35 cm til 4 m. Standard 1,9 m |
| WALL | Avstand til veggen bak pianoet, 5–120 cm. Standard 15 cm |
| SOFT PEDAL | Venstrepedalen holdes nede. Styres også av CC67 |
| UPRIGHT / STUDIO / FELT / LIVING ROOM / PUB / HALL | Startpunkter. De flytter knappene, og stemmingen beholdes |

De andre kontrollene (EQ med fire bånd, rom, sustain-polaritet, stemming og så videre) virker som i FYSISK PIANO.

## Endret i 0.2.0

Mer kropp, og lyden slik den høres fra lytterens plass.

- **Lytteplass.** Før ble lyden hentet i to punkter rett på resonansbunnen. Nå regnes trykket ved to ører ute i rommet, fra hele bunnen, og også via gulvet og veggen. DISTANCE går fra 35 cm til 4 m, og standard er 1,9 m.
- **Kasse av tre.** Frontpanelene, sidene, tangentbunnen og topplokket har fått egne svingninger etter mål og tykkelse. Før bidro kassen med under 1 dB, nå løfter den området under 200 Hz med rundt 2 dB. CASE styrer mengden.
- **Bassen er i fase.** Refleksjoner og stereobredde lager ikke lenger motfase under 200 Hz.
- **Fyldigere grunntone i mellomleiet**, stilt inn etter opptak av ekte pianoer med mikrofonene ute i rommet.
- **Alle 88 tangentene er jevnet på nytt.**

## Målegrunnlag

Stivhet, stemming, anslagspunkt, utklingning, klangbalanse og dynamikk er stilt inn etter målinger på opptak av en 121 cm Yamaha DU1A:
BiVib – Audio-Tactile Piano Sample Library (Papetti, Avanzini og Fontana), doi:10.5281/zenodo.2573232, CC BY-NC-SA 4.0.
Bare måltall er brukt. Ingen lyd fra biblioteket ligger i pluginen.

Klangen på avstand er stilt inn etter måltall fra MAPS (Emiya, Telecom ParisTech 2008, doi:10.5281/zenodo.18160555, CC BY-NC-SA 2.0 FR):
samme piano tatt opp nær og ute i rommet. Ingen lyd derfra ligger i pluginen.

Resonansbunnen følger Ege, Boutillon og Rébillat, «Vibroacoustics of the piano soundboard» (Journal of Sound and Vibration, 2013).

## Test uten lydkort

```sh
cmake -S . -B build -G Ninja -DJUCE_PATH=/sti/til/JUCE -DFYSISKUPRIGHT_BUILD_TESTS=ON -DFYSISKUPRIGHT_COPY_AFTER_BUILD=OFF
cmake --build build --target FysiskUprightOfflineTest
build/FysiskUprightOfflineTest_artefacts/Release/FysiskUprightOfflineTest out
```
