# play

Spielt vorzeichenbehaftete 16-Bit-PCM-WAV-Dateien oder eine Testmelodie über `/snd` ab.

## Aufruf

```
play [-o <output>] [<file>]
play -l
play -w <file>
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-l` | Verfügbare Audioausgänge auf `/snd` samt `connected`- und `active`-Status auflisten. |
| `-o <output>` | Audioausgang wählen (`auto`, `hdmi`, `phones`, `speaker`, `lineout`), optional gefolgt von `<file>`. |
| `-w <file>` | Eine 12-tönige Beispielmelodie als Mono-16-Bit-WAV-Datei mit 24 kHz unter `<file>` erzeugen. |

## Beschreibung

`play` öffnet das Audiogerät `/snd` und gibt eine vorzeichenbehaftete 16-Bit-PCM-WAV-Datei (Mono oder Stereo, 8000–48000 Hz) wieder. Ohne Dateinamen spielt `play` eine kurze aufsteigende 4-Ton-Testmelodie ab. Mit `-l` lassen sich die verfügbaren Ausgänge abfragen, mit `-o` ein Ausgang gezielt auswählen und mit `-w` eine Test-WAV-Datei erzeugen.

## Beispiele

```
play
play -l
play -o phones music.wav
play -w sample.wav
```
