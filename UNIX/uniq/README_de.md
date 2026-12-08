# Quniq

English version: [README.md](README.md)

`Quniq` ist das UNIX-`uniq` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `uniq`, die Moduldatei `Quniq`.

Filtert aufeinanderfolgende gleiche Zeilen.

## Aufruf

```
uniq [-c|-d|-u] [-i] [-f N] [-s N] [-w N] [input [output]]
```

| Option | Bedeutung |
|---|---|
| `-c` | Zeilen mit der Anzahl ihres Vorkommens versehen |
| `-d` | nur doppelte Zeilen, eine je Gruppe |
| `-u` | nur einmalige Zeilen |
| `-i` | Groß-/Kleinschreibung beim Vergleich ignorieren |
| `-f N` | die ersten N Felder nicht vergleichen |
| `-s N` | die ersten N Zeichen nicht vergleichen |
| `-w N` | höchstens N Zeichen vergleichen |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Aufruf `uniq [Optionen] [Eingabe [Ausgabe]]`; `-` oder keine Eingabe ist die Standardeingabe.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
