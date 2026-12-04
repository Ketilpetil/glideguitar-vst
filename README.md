# GlideGuitar VST

MBV / Kevin Shields-inspirert **glide-gitar**-effekt som VST3 / AU / LV2 / Standalone — samme `tr::GlideGuitar`-kjerne som i [Transformator-DAW](https://github.com/Ketilpetil)-en (tast K i GUI-en).

Sju effektblokker i valgfri rekkefølge (serie/parallell, hver med av/på, wet/dry og utgangsnivå):

| Blokk | Beskrivelse |
|---|---|
| FUZZ | myk asymmetrisk diode-softclip + tone-tilt |
| BIGBUFF | hard klipping + mid-scoop (notch) |
| GLIDE | pitch shifter med portamento (±12 st), to lett avstemte stemmer |
| REV-REV | reverse reverb (50 ms – 2 s segmenter) |
| TREM/SHIMMER | AM-tremolo (sinus/firkant/harmonisk) + pustende shimmer-LFO |
| VIBRATO | pitchmodulasjon med wow/flutter, stereo-detunet |
| WIDTH/HAAS | M/S stereobredde med Haas-forsinkelse + pitch på side |

Globale kontroller: inngangsgain, utgangsgain, myk limiter, global dry/wet (tørrsti er latenskompensert).

**Presets (programmer):** Glide Guitar, Soon, To Here Knows When, Only Shallow, Reverse Wash.

## Bygg

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target GlideGuitarVST_All -j
```

JUCE hentes automatisk via FetchContent (eller bruk en lokal checkout i `../JUCE`).

## Installer (macOS)

```bash
cp -R build/GlideGuitarVST_artefacts/Release/VST3/GlideGuitar.vst3 ~/Library/Audio/Plug-Ins/VST3/
cp -R build/GlideGuitarVST_artefacts/Release/AU/GlideGuitar.component ~/Library/Audio/Plug-Ins/Components/
```

Windows/Linux: pakk ut zip-en fra [Releases](../../releases) og legg `GlideGuitar.vst3` i host-ens VST3-mappe.

## Lisens

GPL-3.0 — se [LICENSE](LICENSE).
