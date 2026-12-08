# Qwho

English version: [README.md](README.md)

`Qwho` ist das UNIX-`who` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `who`, die Moduldatei `Qwho`.

Zeigt, wer angemeldet ist.

## Aufruf

```
who [-bHmqsu] [am i]
```

| Option | Bedeutung |
|---|---|
| `-b` | Zeit des letzten Systemstarts |
| `-H` | Spaltenüberschriften |
| `-m` | nur das Terminal des Aufrufers (wie `am i`) |
| `-q` | alle Anmeldenamen und ihre Anzahl |
| `-s` | nur Name, Leitung und Zeit (Standard) |
| `-u` | Prozessnummer der Anmelde-Shell |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Q9 führt keine Anmeldeprotokolle: eine Sitzung ist eine Shell an einem Terminal, deren
Elternprozess keine Shell am selben Terminal ist; ihre Startzeit gilt als Anmeldezeit.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
