# FYSISK PIANO 0.5.0 (ARTINOD)

Fysisk modellert flygel som instrument-plugin. Ingen samples: hver streng, hammer, demper, resonansbunnen, kassen og rommet
regnes ut mens du spiller. AU og VST3 for Mac (Logic Pro er hovedvert), og Standalone for rask prøving.

## Identitet (endres aldri etter at økter er lagret)

| | |
|---|---|
| Produktnavn | FYSISK PIANO (arbeidsnavn) |
| Versjon | 0.5.0 |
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
| DISTANCE | Hvor langt fra pianoet du lytter, 35 cm til 4 m. Nær er rett over strengene. Lenger ute hører du hele instrumentet med lokk, gulv og mer av rommet. Standard 1,9 m |
| CASE | Hvor mye treverket rundt bunnen klinger med: lokk, sarg, tangentbunn og bjelker. 0 = av, standard 1, opp til 2 |
| **EQ** | Fire bånd med variabel Q på alle. Kurven over knappene viser nøyaktig det du hører |
| LOW / FREQ / Q | Lavt bånd, ±15 dB, 20 Hz–1 kHz. Hylle som standard, eller klokke med LOW BELL. Som hylle gir Q 0.71 en ren hylle, og høyere Q gir en skarpere kne med en liten motsatt bølge |
| LOW MID / FREQ / Q | Mellomtone 1 (klokke), ±15 dB, 40 Hz–2 kHz, Q 0.2–10 |
| HIGH MID / FREQ / Q | Mellomtone 2 (klokke), ±15 dB, 300 Hz–16 kHz, Q 0.2–10 |
| HIGH / FREQ / Q | Høyt bånd, ±15 dB, 1–20 kHz. Hylle som standard, eller klokke med HIGH BELL |
| EQ ON | Av/på for å sammenligne |
| **ROOM** | |
| Romtype | Studio (lite, dempet), Room, Chamber (lite og levende), Hall (konsertsal), Church (lang steinklang) og Plate (tett og lys) |
| AMOUNT | Hvor mye romklang. Standard 30 % |
| DECAY | Klangtid i forhold til romtypen, 0.5x–2x |
| **OUTPUT** | |
| VOLUME | Utgangsnivå, −30 til +12 dB |
| **PEDALER** | |
| NORMAL / INVERTED / OFF | Polaritet for sustain-pedalen (CC64). INVERTED er for pedaler som virker baklengs, altså gir sustain når de er sluppet. OFF ignorerer pedalen. Før pedalen har sendt noe, regnes den som ikke tråkket i begge retninger |
| SUSTAIN HOLD | Holder sustain nede uten pedal. Kommer i tillegg til den ekte pedalen |
| UNA CORDA | Venstrepedalen holdes nede. Den styres også av CC67 |

## Endret i 0.5.0

Mer kropp, og lyden slik den høres fra lytterens plass.

- **Lytteplass.** Før ble lyden hentet i to punkter rett på resonansbunnen. Nå regnes trykket ved to ører ute i rommet, fra hele bunnen, og også via lokket og gulvet. DISTANCE går fra 35 cm til 4 m, og standard er 1,9 m.
- **Kasse av tre.** Lokk, sarg, tangentbunn, klaff og bjelker har fått egne svingninger etter mål og tykkelse. Før bidro kassen med under 1 dB, nå løfter den området under 200 Hz med rundt 2 dB. CASE styrer mengden.
- **Bassen er i fase.** Venstre og høyre kanal sto delvis i motfase under 200 Hz, så bassen ble svekket når høyttalerne spilte sammen.
- **Fyldigere grunntone i mellomleiet**, stilt inn etter opptak av ekte pianoer med mikrofonene ute i rommet.
- **Alle 88 tangentene er jevnet på nytt.**

Klangen på avstand er stilt inn etter måltall fra MAPS (Emiya, Telecom ParisTech 2008, doi:10.5281/zenodo.18160555, CC BY-NC-SA 2.0 FR):
samme piano tatt opp nær og ute i rommet. Ingen lyd derfra ligger i pluginen.

Økter lagret med 0.4.0 åpnes som før, men låter annerledes. MIC-verdien leses nå som lytteavstand.

## Endret i 0.4.0

Kraftigere og lengre tone, særlig i diskanten. Dette er målt mot opptak av et ekte konsertflygel.

- **Hammerslaget i diskanten er mykere.** Hammere, skaft og tangenter er lettere der oppe. Før var slaget 10–15 dB for sterkt i forhold til tonen.
- **Den lange etterklangen er på plass i mellomleiet.** Et ekte flygel klinger ut i to trinn: først raskt, så en lang etterklang. C4 holder nå omtrent −30 dB etter 2–3 sekunder, som opptaket. Før falt den til −50 dB.
- **Lengre klangtid i diskanten.**
- **Styrken er jevnet på nytt over alle 88 tangentene.** Tonen måles nå uten hammerslaget. Den er jevn opp til C7 og faller bare 3 dB mot C8.
- **Grunnkarakteren er den samme som før.** Ingen endringer i EQ, rom eller mikrofon.

## Endret i 0.3.0

- **Ny EQ.** Den har fire bånd med variabel Q på alle, og det lave og høye båndet kan være hylle eller klokke.
- **Presise klokker.** Klokkefiltrene er «matchet» mot analoge filtre, så de beholder formen også høyt i diskanten. Vanlige digitale EQ-er klemmer kurven sammen der.
- **Ingen klikk.** EQ-en glir over ca. 20 ms når du vrir på en knapp eller automatiserer, så den verken klikker eller «zipper».
- **EQ før rommet.** EQ-en sitter nå på selve pianoet, før romklangen, slik en lydtekniker ville EQ-et instrumentet.
- **Kurvevisning** av EQ-en.
- **Grunnlyden er urørt.** Den er den samme som i 0.1.0, og med EQ-en flat er lyden identisk.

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
