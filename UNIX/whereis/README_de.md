# Qwhereis

English version: [README.md](README.md)

`Qwhereis` ist das UNIX-`whereis` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `whereis`, die Moduldatei `Qwhereis`.

Findet Programm-, Quell- und Handbuchdateien von Befehlen.

## Aufruf

```
whereis [-bms] [-B dir... -f] [-M dir... -f] [-S dir... -f] name ...
```

| Option | Bedeutung |
|---|---|
| `-b` | nur Programme |
| `-m` | nur Handbuchseiten |
| `-s` | nur Quellen |
| `-B Verz...` | Programmverzeichnisse (statt PATH, /dd/CMDS), Ende mit -f |
| `-M Verz...` | Handbuchverzeichnisse (statt MANPATH, /dd/SYS/MAN) |
| `-S Verz...` | Quellverzeichnisse (statt /dd/SRC) |
| `-f` | Ende einer Verzeichnisliste, danach folgen die Namen |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Ein Modul im Speicher erscheint als `name (module)`.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
