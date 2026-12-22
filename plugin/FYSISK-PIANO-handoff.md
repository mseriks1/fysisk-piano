# FYSISK PIANO: overlevering

**Status 0.1.0:** Første plugin-versjon av motoren fra web-prototypen, med samme lyd og samme kode (`Core/engine`).

**Testet på Linux med JUCE 9.0.5:**

- VST3 og Standalone bygger uten advarsler i egen kode.
- Offline-testen gir 24 av 24 sjekker OK.

**Ikke testet:** AU-bygget og auval kan bare kjøres på Mac. START.command gjør begge deler.

## Oppbygning

| | |
|---|---|
| `Core/engine/piano.*` | Hele den fysiske modellen. Ren C++17 uten JUCE og uten allokering i lydtråden, så den samme koden bygges til WebAssembly |
| `Source/Parameters.h` | Alle parametere og hvordan de mappes til motoren. Id-ene må aldri endres, og nye legges til sist |
| `Source/PluginProcessor.*` | MIDI deles opp sample-nøyaktig. Her ligger CC64 med polaritet, CC67, CC120 og CC123, og overtoningen mellom gammelt og nytt piano |
| `Source/PluginEditor.*` | Brukerflaten, i samme stil som EVEN LEVEL |
| `Tests/OfflineTest.cpp` | Test uten lydkort |

## Viktig

- **Ombygging i bakgrunnen.** SUSTAIN, UNISON, TUNING, STRETCH og WIDTH krever at strengene designes på nytt, noe som tar
  omtrent 0,7 s. `DesignWorker` bygger da et helt nytt `piano::Piano` på omtrent 7 MB, og lydtråden toner over til det.
  Det gamle pianoet frigjøres i arbeidstråden, aldri i lydtråden.
- **Debug-bygg er tregt.** Strengedesignet tar flere sekunder i Debug, så bygg alltid med Release.
- **Pedaler.** Pedalstøy er en egen parameter (`P_PEDALNOISE`) og påvirkes ikke av ACTION.
- **Eget lydspor for pedalen.** Sustain-pedalen har sin egen lyd: et dunk fra trestangen inn i mekanikk-modene, og
  filtstøy fra demperne. Når demperne løftes, får også de frie strengene et lite støydytt.
