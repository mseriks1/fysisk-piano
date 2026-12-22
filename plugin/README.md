# FYSISK PIANO 0.2.0 (ARTINOD)

Fysisk modellert flygel som instrument-plugin. Ingen samples: hver streng, hammer, demper, resonansbunnen, kassen og rommet
regnes ut mens du spiller. AU og VST3 for Mac (Logic Pro er hovedvert), og Standalone for rask prøving.

## Identitet (endres aldri etter at økter er lagret)

| | |
|---|---|
| Produktnavn | FYSISK PIANO (arbeidsnavn) |
| Versjon | 0.2.0 |
| AU | `aumu FyPn Artn` (instrument: MIDI inn, stereo ut) |
| Bundle | `no.artinod.fysiskpiano` |
| Produsent | ARTINOD (`Artn`) |

Identiteten kommer fra `tools/fysiskpiano_id.py`. En versjonsbump gjøres på fire steder: `CMakeLists.txt` (VERSION),
`tools/fysiskpiano_id.py` og overskriften her. Kjør så `python3 tools/verify-source-version.py .`.

## Bygge og installere på Mac

Dobbeltklikk `START.command`, akkurat som for EVEN LEVEL. Skriptet gjør dette:

1. Sjekker verktøyene: python3, cmake, ninja og Xcode Command Line Tools.
2. Finner en lokal JUCE-mappe. Det er den samme som de andre ARTINOD-pluginene bruker, også `~/Documents/EvenLevel`, og
   ingenting lastes ned.
3. Bygger AU og VST3 (Release), pakker dem og sjekker identiteten.
4. Installerer for din bruker etter at du skriver `INSTALLER`. Eksisterende FYSISK PIANO sikkerhetskopieres, og AU-en
   valideres med `auval`.

Alt havner i `~/Documents/FysiskPiano`, og loggen ligger i `Builds/`.

Finner skriptet ikke JUCE, kjører du dette og deretter START.command på nytt:

```sh
export FYSISKPIANO_JUCE_DIR=/sti/til/JUCE
```

Pianomotoren ligger i `Core/engine` i denne pakken. Kjører du START.command rett fra git-repoet, hentes motoren fra
`../engine`.

## Bruk i Logic Pro

Lag et Software Instrument-spor og velg Instrument → AU Instruments → ARTINOD → FYSISK PIANO.

Første gang tar det omtrent et halvt sekund før lyden er klar. Da designes 230 strenger for samplingsfrekvensen.

## Kontroller

| Kontroll | Hva den gjør |
|---|---|
| CONCERT / STUDIO / POP / WARM / HALL / CHURCH | Startpunkter. De flytter hammer-, kropp-, tone- og romknappene. Stemmingen beholdes |
| **HAMMER & ACTION** | |
| HARDNESS | Hvor hard hammerfilten er. Myk gir rund og varm lyd, hard gir lys og perkussiv lyd. Standard 1.00x |
| VELOCITY | Anslagskurven: hvor hardt du må spille for forte. Høyere tall betyr at du må spille hardere. Standard 1.60 |
| ACTION | Mekanikklyd: tangentbunn, hammer og dempere når du slipper. Standard 1.00x |
| PEDAL NOISE | Valgfri pedalstøy fra pedalmekanikken (trestang og lyre) og demperne som løftes og lander. Når demperne løftes, får de frie strengene et lite dytt. 0 = av. Standard 0.50x |
| **STRINGS** | |
| SUSTAIN | Hvor lenge strengene klinger. Standard 1.00x |
| UNISON | Hvor ulikt de 2–3 strengene i hver tone er stemt: langsom svevning og etterklang. 0 = helt rent, høyt = honky tonk. Standard 1.00x |
| CHARACTER | Strengenes ulinearitet: metallisk knurr og fantompartialer i hardt spilt bass. Standard 1.00x |
| TUNING A4 | Stemmetone, 415–466 Hz. Standard 440 Hz |
| STRETCH | Strekkstemming: bassen litt lavt og diskanten litt høyt, slik en pianostemmer gjør. 0 = likesvevende, 1 = vanlig konsertstemming. Standard 1.00x |
| **BODY** | |
| BOARD | Hvor mye av lyden som kommer fra resonansbunnen og kassen, mot strengene alene. Standard 100 % |
| RESONANCE | Sympatetisk resonans: frie strenger som klinger med, mest med sustain-pedalen nede. Standard 1.00x |
| LID | Hvor åpent lokket er. Lukket gir svakere og mørkere diskant. Standard: åpent |
| WIDTH | Stereobredde: bass til venstre, diskant til høyre. Standard 70 % |
| MIC | Mikrofonavstand. Nær gir direkte, klar og nær lyd. Fjern gir mer refleksjoner fra lokk og gulv, mer kasse og mykere diskant. Standard 30 % |
| **EQ** | |
| BASS / FREQ | Bass-hylle, ±15 dB, 40–500 Hz (standard 120 Hz) |
| LOW MID / FREQ / Q | Parametrisk klokke for kropp og varme, ±15 dB, 100–1500 Hz, Q 0.3–4 |
| HIGH MID / FREQ / Q | Parametrisk klokke for presens og klarhet, ±15 dB, 0,8–10 kHz, Q 0.3–4 |
| TREBLE / FREQ | Diskant-hylle, ±15 dB, 1,5–16 kHz (standard 3 kHz) |
| **ROOM** | |
| Romtype | Studio (lite, dempet), Room, Chamber (lite og levende), Hall (konsertsal), Church (lang steinklang) og Plate (tett og lys) |
| AMOUNT | Hvor mye romklang. Standard 20 % |
| DECAY | Klangtid i forhold til romtypen, 0.5x–2x |
| **OUTPUT** | |
| VOLUME | Utgangsnivå, −30 til +12 dB |
| **PEDALER** | |
| NORMAL / INVERTED / OFF | Polaritet for sustain-pedalen (CC64). INVERTED er for pedaler som virker baklengs, altså gir sustain når de er sluppet. OFF ignorerer pedalen. Før pedalen har sendt noe, regnes den som ikke tråkket i begge retninger |
| SUSTAIN HOLD | Holder sustain nede uten pedal. Kommer i tillegg til den ekte pedalen |
| UNA CORDA | Venstrepedalen holdes nede. Den styres også av CC67 |

## Endret i 0.2.0

- Strengenes øvre overtoner lever lenger, særlig i bassen. Målt mot opptak av et ekte konsertflygel døde de 20–30 dB for fort,
  og det var det som ga den dunkle lyden.
- Mer kropp rundt 500 Hz, og nærmere mikrofon og mindre romklang som standard. Pianoet høres ikke lenger «langt borte» ut.
- Nye kontroller: MIC (mikrofonavstand) og full EQ med fire bånd.

Klaviaturet nederst kan spilles med musen, og det er nyttig i Standalone. Lampene SUSTAIN og UNA CORDA viser pedalene.

## Hva som skjer når du vrir på knappene

De fleste knappene virker med en gang, også mens du spiller. Fem av dem endrer selve strengene: SUSTAIN, UNISON, TUNING A4,
STRETCH og WIDTH. Når du slipper en av dem, bygges alle 230 strengene på nytt i bakgrunnen, noe som tar omtrent 0,7 sekunder.
Så tones det over til det nye pianoet på 30 ms. Toner som klinger akkurat da, toner ut. Statuslinjen viser
«Rebuilding strings ...» mens dette skjer.

## CPU

Med alle 88 tangenter i sving (pedal nede) bruker motoren omtrent to tredjedeler av én kjerne. Med vanlig spill er det langt
mindre, fordi tangenter som har klinget ut, ikke regnes ut. Pluginen har ingen latens.

## Test uten lydkort

```sh
cmake -S . -B build -G Ninja -DJUCE_PATH=/sti/til/JUCE -DFYSISKPIANO_BUILD_TESTS=ON -DFYSISKPIANO_COPY_AFTER_BUILD=OFF
cmake --build build --target FysiskPianoOfflineTest
build/FysiskPianoOfflineTest_artefacts/Release/FysiskPianoOfflineTest out
```

Testen sjekker dette:

- busser og MIDI
- at akkorder klinger uten NaN og uten klipping
- sustain-polaritet (normal, invertert, av og hold)
- una corda
- ombygging til 432 Hz, der A4 måles til 431,8 Hz
- alle romtyper med ytterverdier for tone og pedalstøy
- lagring og gjenoppretting av tilstand
- editoren

Den skriver også `out/editor.png` og `out/plugin-demo.wav`.
