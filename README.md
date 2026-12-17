# Fysisk piano

Et piano basert på fysisk modellering. All lyd regnes ut i sanntid fra en
modell av strenger, hammere, dempere og resonansbunn, uten samplede opptak.

## Status

**Steg 1: Prototype i nettleseren.** Åpne `dist/fysisk-piano.html` i Chrome.
Du kan spille med musen, med tastaturet på Macen eller med et MIDI-keyboard.

## Modellen (engine/)

| Del | Hvordan |
|---|---|
| Strenger | Digital waveguide som er delt der hammeren treffer. 1–3 strenger per tone. |
| Inharmonisitet | Allpass-kaskader. Det brukes andreordens filtre i bassen og førsteordens i diskanten, og de tilpasses slik at overtonene treffer `f_k = k·f0·√(1+Bk²)`. |
| Tap | Et énpolsfilter som er tilpasset etterklangstiden både ved grunntonen og ved høye frekvenser. |
| Hammer | Ikke-lineær filt (`F = K·x^p`) som løses implisitt mot strengens impedans hver sample. |
| Steg og svevning | Unison-strengene møtes i en felles steg med endelig impedans. Det gir dobbel utklingning og svevninger. |
| Dempere | Demperne slipper og lander med en kort overgang. Over F#6 er det ingen dempere. |
| Pedaler | Sustain-pedalen lar alle strenger resonere sympatetisk. Una corda gjør at hammeren treffer færre strenger, med mykere filt. |
| Kropp | Høypassfilter og et nettverk av forsinkelseslinjer med tilbakekobling (FDN) som resonansbunn. |

Motoren bruker ingen dynamisk minneallokering. Den kompileres både som vanlig C++
(for pluginen senere) og som frittstående WebAssembly uten libc.

## Bygge

```sh
./tools/build_web.sh                       # WebAssembly + dist/fysisk-piano.html
g++ -O2 -std=c++17 -o build/render tools/render.cpp engine/piano.cpp
./build/render --info                      # design per tangent + CPU-test
./build/render tests/chords.txt out/chords.wav
```
