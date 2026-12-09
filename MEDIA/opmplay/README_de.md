# opmplay

Spielt VGM-Dateien (Video Game Music, das offene Register-Log-Format für
Soundchips) über den FM-Chip YM2151 (`/snd`). Ausgeführt werden die
YM2151-Schreibzugriffe und die Wartezeiten; Befehle für andere Chips werden
übersprungen.

Englische Fassung: [README.md](README.md)

## Aufruf

```
opmplay <file.vgm>
opmplay -?    Aufruftext zeigen (Exit-Status 0)
```

Abbruch mit ^C. Gepackte `.vgz`-Dateien vorher auf dem Wirt entpacken. Das
Programm meldet `opmplay: playing (^C stops)` und am Ende `opmplay: finished`.
Fehler gehen auf die Fehlerausgabe, z. B.
`opmplay: can't open '/dd/MUSIC/x.vgm' - Error #000:216`; der Exit-Code ist
die Fehlernummer. Die Meldungen des Programms sind englisch.

## Voraussetzung

Treiber `ym2151` und Deskriptor `snd` aus Q9-Port (`SCF/`) müssen geladen
sein.

## Tests

Boot-Tests in Q9-Flux: `Q9-Flux-68k/test/expect/test_opmplay_run.exp` und
`test_media_errors.exp` (mit `Q9_AUDIO=0` ohne Ton).
