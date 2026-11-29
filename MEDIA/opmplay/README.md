# opmplay

Spielt VGM-Dateien (Video Game Music, das offene Register-Log-Format für
Soundchips) über den FM-Chip YM2151 (`/snd`). Ausgeführt werden die
YM2151-Schreibzugriffe und die Wartezeiten; Befehle für andere Chips werden
übersprungen.

## Aufruf

```
opmplay <datei.vgm>
```

Abbruch mit ^C. Gepackte `.vgz`-Dateien vorher auf dem Wirt entpacken. Fehler
gehen auf die Fehlerausgabe, z. B.
`opmplay: kann /dd/MUSIC/x.vgm nicht oeffnen - Fehler #000:216`; der
Exit-Code ist der Fehlercode.

## Voraussetzung

Treiber `ym2151` und Deskriptor `snd` aus Q9-Port (`SCF/`) müssen geladen
sein.

## Test

Boot-Test in Q9-Flux: `Q9-Flux-68k/test/expect/test_opmplay_run.exp`
(mit `Q9_AUDIO=0` ohne Ton).
