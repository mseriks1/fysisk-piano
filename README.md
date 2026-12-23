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
| Strengemål | Lengde, diameter og spenning regnes fra en ekte mensur. Diskanten har rene stålstrenger, og bassen (til og med B2) har stålkjerne med kobbervikling. Impedansen er `Z = √(Tμ)`. |
| Inharmonisitet | Allpass-kaskader. Det brukes andreordens filtre i bassen og førsteordens i diskanten, og de tilpasses slik at overtonene treffer `f_k = k·f0·√(1+Bk²)`. |
| Tap | Fysiske tap i strengen: luftmotstand, indre friksjon i metallet og viskoelastisk bøyetap som øker med `Bk²` (mer i viklede strenger). Et énpolsfilter tilpasses disse over alle partialene, og grunntonen treffes nøyaktig. Hver streng i et kor har litt ulik stivhet, og koret er stemt innen en brøkdel av en cent. |
| Hammer | Hode med to filtlag (myk ytterfilt over hard underfilt) og hysterese, montert på et fleksibelt treskaft (to masser). Løses implisitt mot strengens impedans. Treffet er litt ujevnt fordelt på unison-strengene. |
| Steg | Admittansen består av en resistiv del og 16 moder fra resonansbunnen, valgt der hver tangent sitter på steget. Vertikalt plan kobles sterkt og horisontalt svakt, og det gir dobbel utklingning og svevninger. |
| Strengelyd | Spenningsmodulasjon (fantompartialer) og longitudinale moder (×12–22 grunntonen) i bass og mellomregister. Duplex-segmenter i diskanten. |
| Dempere | Demperne slipper og lander med en kort overgang. Over F#6 er det ingen dempere, og de strengene klinger alltid med sympatetisk. |
| Pedaler | Sustain-pedalen lar alle strenger resonere sympatetisk. Una corda gjør at hammeren treffer færre strenger, med mykere filt. |
| Resonansbunn | En ortotrop granplate med ribber og bombering: 160 moder med tap og utstråling som følger frekvensen. Steget driver platen i 8 soner. Modene er utjevnet slik at bunnen farger lyden ujevnt mode for mode uten å vippe klangbalansen. Over og mellom platemodene tar et tett nettverk (16 linjer, Hadamard) over, slik bunnen oppfører seg når modene overlapper. Nesten all lyd går gjennom bunnen, ikke rett fra strengene. |
| Mikrofoner | To mikrofoner hører hver mode med ulik styrke og fase (gangforskjell), pluss tidlige refleksjoner fra lokk og gulv. Det gir et bredt, lite korrelert stereobilde som i ekte opptak. |
| Kropp og mekanikk | Rammen (6 moder), en kasse-FDN og treverket i mekanikken (tangentbunn, tangent, mekanikkbjelke og hammerskaft) som klinger når tangenten treffer bunnen. |
| Rom | 4 diffusorer inn i et Hadamard-FDN med 16 modulerte linjer, uten metallisk ringing. Seks romtyper (Studio, Room, Chamber, Hall, Church, Plate) med egen størrelse, klangtid, absorpsjon og predelay. |
| Pedalstøy | Valgfri: trestangen og lyren gir et dunk inn i mekanikk-modene, demperfilten gir et kort strøk, og når demperne løftes, får de frie strengene et lite dytt. |
| Tone | Bass (hylle ved 120 Hz), lyshet (hylle ved 3 kHz) og lokk (lukket lokk demper diskanten). Stemmetone A4 og strekkstemming kan justeres. |

Motoren bruker ingen dynamisk minneallokering. Den kompileres både som vanlig C++
(for pluginen senere) og som frittstående WebAssembly uten libc.

## Plugin (AU/VST3)

`plugin/` er en JUCE-plugin (instrument, `aumu FyPn Artn`) med samme motor. Den har alle parametere, valgfri pedalstøy,
sustain-pedal med valgbar polaritet, una corda, romtyper og tonekontroller. Bygg den på Mac med `plugin/START.command`, som
bruker din lokale JUCE. Detaljer står i `plugin/README.md`. `tools/make_plugin_zip.sh` pakker kilden til
`dist/FysiskPiano-<versjon>.zip`.

## Upright

Motoren modellerer to instrumenter: flygelet (standard) og et opprettstående piano på 121 cm. Alt som skiller dem, er data i
`engine/upright_spec.inc`: mensur, hammere, resonansbunn, bassteg, kasse og mekanikk. Uprighten har i tillegg øvepedal-filt,
avstand til veggen og en venstrepedal som flytter hammerne nærmere. Den bygges som en egen plugin, FYSISK UPRIGHT, fra den samme kilden.
Se `plugin/upright/README.md`.

```sh
./tools/build_web.sh upright               # dist/fysisk-upright.html
./tools/make_upright_zip.sh                # dist/FysiskUpright-<versjon>.zip
./build/render --upright tests/chords.txt out/upright.wav
```

## Bygge

```sh
./tools/build_web.sh                       # WebAssembly + dist/fysisk-piano.html
g++ -O2 -std=c++17 -o build/render tools/render.cpp engine/piano.cpp
./build/render --info                      # design per tangent + CPU-test
./build/render tests/chords.txt out/chords.wav
```

## Kalibrering mot et ekte flygel

`tools/analysis/calibrate.sh` lager toner med modellen og sammenligner dem med opptak av et ekte flygel. Opptakene er fra University of Iowa Musical Instrument Samples, som er fritt tilgjengelige. Legg AIFF-filene i `$REF`. Skriptet sammenligner partialnivåene 30–430 ms etter anslaget, inharmonisiteten og utklingningen over 7 sekunder for C2, C4 og C6 ved mf og ff.
