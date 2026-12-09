# Qwc

English version: [README.md](README.md)

`Qwc` ist das UNIX-`wc` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `wc`, die Moduldatei `Qwc`.

Zählt Zeilen, Wörter und Bytes (`-` oder keine Datei: Standardeingabe).

## Aufruf

```
wc [-clmwL] [file ...]
```

| Option | Bedeutung |
|---|---|
| `-c` | Bytes |
| `-l` | Zeilen |
| `-m` | Zeichen |
| `-w` | Wörter |
| `-L` | Länge der längsten Zeile |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Ohne Option: Zeilen, Wörter und Bytes; bei mehreren Dateien folgt eine Summenzeile. CR, LF und
CR LF zählen je als ein Zeilenende.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
