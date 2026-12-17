# Fysisk piano

Et piano basert på fysisk modellering. All lyd regnes ut i sanntid fra en
modell av strenger, hammere, dempere og resonansbunn, uten samplede opptak.

## Status

**Steg 1: Prototype i nettleseren.** Åpne `dist/fysisk-piano.html` i Chrome.
Du kan spille med musen, med tastaturet på Macen eller med et MIDI-keyboard.

## Modellen (engine/)

| Del | Hvordan |
|---|---|
| Strenger | Digital waveguide som er delt der hammeren treffer. 1–3 strenger per tone, hver med to svingeplan (vertikalt og horisontalt) som er litt ulikt stemt. |
| Inharmonisitet | Allpass-kaskader. Det brukes andreordens filtre i bassen og førsteordens i diskanten, og de tilpasses slik at overtonene treffer `f_k = k·f0·√(1+Bk²)`. |
| Tap | Et énpolsfilter som er tilpasset etterklangstiden både ved grunntonen og ved høye frekvenser. |
| Hammer | Ikke-lineær filt med hysterese, `F = K·[(1+ε)xᵖ − ε·xᵖ(t−1)]`, som løses implisitt mot strengens impedans. Treffet er litt ujevnt fordelt på unison-strengene. |
| Steg | Admittansen består av en resistiv del og 16 moder fra resonansbunnen. Moderne har et eget mønster langs steget, så hver partial klinger ut ulikt. Vertikalt plan kobles sterkt og horisontalt svakt, og det gir dobbel utklingning og svevninger. |
| Strengelyd | Spenningsmodulasjon (fantompartialer) og longitudinale moder (×12–22 grunntonen) i bass og mellomregister. Duplex-segmenter i diskanten. |
| Dempere | Demperne slipper og lander med en kort overgang. Over F#6 er det ingen dempere. |
| Pedaler | Sustain-pedalen lar alle strenger resonere sympatetisk. Una corda gjør at hammeren treffer færre strenger, med mykere filt. |
| Kropp | Resonansbunnen har 96 moder, i tillegg til kasse-FDN, et rom med 16 linjer og et tangent- og hammerstøt som går gjennom resonansbunnen. |

Motoren bruker ingen dynamisk minneallokering. Den kompileres både som vanlig C++
(for pluginen senere) og som frittstående WebAssembly uten libc.

## Bygge

```sh
./tools/build_web.sh                       # WebAssembly + dist/fysisk-piano.html
g++ -O2 -std=c++17 -o build/render tools/render.cpp engine/piano.cpp
./build/render --info                      # design per tangent + CPU-test
./build/render tests/chords.txt out/chords.wav
```

## Kalibrering mot et ekte flygel

`tools/analysis/calibrate.sh` lager toner med modellen og sammenligner dem med opptak av et ekte flygel. Opptakene er fra University of Iowa Musical Instrument Samples, som er fritt tilgjengelige. Legg AIFF-filene i `$REF`. Skriptet sammenligner partialnivåene 30–430 ms etter anslaget, inharmonisiteten og utklingningen over 7 sekunder for C2, C4 og C6 ved mf og ff.
