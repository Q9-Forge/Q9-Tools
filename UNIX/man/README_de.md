# Qman

English version: [README.md](README.md)

`Qman` ist das UNIX-`man` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `man`, die Moduldatei `Qman`.

Zeigt Handbuchseiten an; ohne Seite den Hilfetext des Befehls (`name -?`).

## Aufruf

```
man [-M path] [-w] [section] name ...
man -k keyword ...    (apropos)
man -f name ...       (whatis)
```

| Option | Bedeutung |
|---|---|
| `-f` | einzeilige Beschreibung jedes Namens (whatis) |
| `-k` | einzeilige Beschreibungen nach Stichwörtern durchsuchen (apropos) |
| `-M Pfad` | Handbuchverzeichnisse, durch `:` getrennt (Standard: MANPATH oder /dd/SYS/MAN) |
| `-w` | Ort der Seite ausgeben statt sie anzuzeigen |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Eine Seite ist eine Textdatei `name.Abschnitt`, `name` oder `name.txt`. Die Seiten der UNIX-
Werkzeuge liegen in `UNIX/manpages/` und gehören nach `/dd/SYS/MAN`.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
