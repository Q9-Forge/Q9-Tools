# Qbanner

English version: [README.md](README.md)

`Qbanner` ist das UNIX-`banner` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `banner`, die Moduldatei `Qbanner`.

Gibt Zeichenketten in großen Buchstaben aus (7 Zeilen hoch, eigene 5×7-Schrift).

## Aufruf

```
banner [-c char] [-w width] string ...
```

| Option | Bedeutung |
|---|---|
| `-c Zeichen` | Buchstaben mit diesem Zeichen zeichnen (Standard #) |
| `-w Breite` | Ausgabebreite in Spalten (Standard 80); längere Texte werden umbrochen |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Jedes Argument wird ein eigenes Banner. Ohne Argument endet banner mit Status 2.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
