# Qman

English version: [README.md](README.md)

`Qman` ist das UNIX-`man` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `man`, die Moduldatei `Qman`.

Zeigt Handbuchseiten an; ohne Seite den Hilfetext des Befehls (`name -?`).

## Aufruf

```
man [-r] [-L Sprache] [-M Pfad] [-w] [Abschnitt] Name ...
man -k Stichwort ...    (apropos)
man -f Name ...         (whatis)
```

| Option | Bedeutung |
|---|---|
| `-f` | einzeilige Beschreibung jedes Namens (whatis) |
| `-k` | einzeilige Beschreibungen nach Stichwörtern durchsuchen (apropos) |
| `-L Sprache` | Sprachverzeichnis direkt wählen (z. B. `DE`, `EN`) |
| `-M Pfad` | Handbuchverzeichnisse, durch `:` getrennt (Standard: `MANPATH` oder `/dd/SYS/MAN`) |
| `-r` | Rohtext ohne ANSI-Markdown-Formatierung |
| `-w` | Ort der Seite ausgeben statt sie anzuzeigen |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Sprache und Abschnitte

Seiten werden pro Verzeichnis in `<dir>/<LANGUAGE>/`, danach in `<dir>/<LANGDEFAULT>/`
(Standard `EN`) und zuletzt direkt in `<dir>/` gesucht. Eine Seite heißt `Name.Abschnitt`
(`.1`–`.9`), `Name` oder `Name.txt`. Zum Blättern mit `more` kombinieren: `man dir ! more`.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
