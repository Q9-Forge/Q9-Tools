# Qcat

English version: [README.md](README.md)

`Qcat` ist das UNIX-`cat` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `cat`, die Moduldatei `Qcat`.

Hängt Dateien aneinander und gibt sie aus (`-` oder keine Datei: Standardeingabe).

## Aufruf

```
cat [-AbeEnstTuv] [file ...]
```

| Option | Bedeutung |
|---|---|
| `-A` | wie -vET |
| `-b` | nichtleere Ausgabezeilen nummerieren |
| `-e` | wie -vE |
| `-E` | $ am Ende jeder Zeile anzeigen |
| `-n` | alle Ausgabezeilen nummerieren |
| `-s` | mehrere Leerzeilen hintereinander zu einer zusammenfassen |
| `-t` | wie -vT |
| `-T` | Tabulatoren als ^I anzeigen |
| `-u` | ignoriert |
| `-v` | Steuerzeichen in ^- und M--Schreibweise anzeigen |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Zeilenenden CR (Q9) und LF werden beide erkannt und unverändert ausgegeben.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
