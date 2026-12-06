# mp3play

Spielt MP3-, WAV- und FLAC-Dateien über den Audio-Decoder VS1053b (`/mp3`).
FLAC geht bis 192 kHz und 24 Bit; über 48 kHz rechnet der Decoder herunter.

Englische Fassung: [README.md](README.md)

## Aufruf

```
mp3play <file.mp3|file.wav|file.flac>
mp3play -?    Aufruftext zeigen (Exit-Status 0)
```

Abbruch mit ^C. Sobald die Abtastrate bekannt ist, meldet das Programm das
Format (`mp3play: FLAC 48000 Hz Stereo`), am Ende die gespielte Zeit
(`mp3play: finished after 196 s`). Fehler gehen auf die Fehlerausgabe, z. B.
`mp3play: can't open '/dd/MUSIC/x.mp3' - Error #000:216`; der Exit-Code ist
die Fehlernummer. Die Meldungen des Programms sind englisch.

## Voraussetzung

Treiber `vs1053` und Deskriptor `mp3` aus Q9-Port (`SCF/`) müssen geladen
sein, z. B. `load /dd/CMDS/BOOTOBJS/vs1053` und `load /dd/CMDS/BOOTOBJS/mp3`.

## Tests

Boot-Tests in Q9-Flux: `Q9-Flux-68k/test/expect/test_mp3play_run.exp` und
`test_media_errors.exp` (mit `Q9_AUDIO=0` ohne Ton).
