# mp3play

Spielt MP3-, WAV- und FLAC-Dateien über den Audio-Decoder VS1053b (`/mp3`).
FLAC geht bis 192 kHz und 24 Bit; über 48 kHz rechnet der Decoder herunter.

## Aufruf

```
mp3play <datei.mp3|datei.wav|datei.flac>
```

Abbruch mit ^C. Sobald die Abtastrate bekannt ist, meldet das Programm das
Format (`mp3play: FLAC 48000 Hz Stereo`), am Ende die gespielte Zeit
(`mp3play: Ende nach 196 s`). Fehler gehen auf die Fehlerausgabe, z. B.
`mp3play: kann /dd/MUSIC/x.mp3 nicht oeffnen - Fehler #000:216`; der
Exit-Code ist der Fehlercode.

## Voraussetzung

Treiber `vs1053` und Deskriptor `mp3` aus Q9-Port (`SCF/`) müssen geladen
sein, z. B. `load /dd/CMDS/BOOTOBJS/vs1053` und `load /dd/CMDS/BOOTOBJS/mp3`.

## Test

Boot-Test in Q9-Flux: `Q9-Flux-68k/test/expect/test_mp3play_run.exp`
(mit `Q9_AUDIO=0` ohne Ton).
