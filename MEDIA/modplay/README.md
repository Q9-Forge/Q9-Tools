# modplay

Spielt 4-Kanal-MOD-Dateien (ProTracker/NoiseTracker, Kennung `M.K.`, `M!K!`,
`FLT4` oder `4CHN`, 31 Samples) über den Sample-Chip GF1 (`/gus`). Wie auf dem
Amiga liegen die Samples im Klangchip; der 68k führt nur die Muster aus.

## Aufruf

```
modplay <datei.mod>
```

Abbruch mit ^C. Die Samples dürfen zusammen höchstens 1 MB groß sein. Fehler
gehen auf die Fehlerausgabe, z. B.
`modplay: kann /dd/MUSIC/x.mod nicht oeffnen - Fehler #000:216`; der
Exit-Code ist der Fehlercode.

## Voraussetzung

Treiber `gf1` und Deskriptor `gus` aus Q9-Port (`SCF/`) müssen geladen sein.

## Test

Boot-Test in Q9-Flux: `Q9-Flux-68k/test/expect/test_modplay_run.exp`
(mit `Q9_AUDIO=0` ohne Ton).
