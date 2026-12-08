# Qtree

English version: [README.md](README.md)

`Qtree` ist das UNIX-`tree` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `tree`, die Moduldatei `Qtree`.

Zeigt Verzeichnisinhalte als Baum (ASCII-Linien).

## Aufruf

```
tree [-adfhirst] [-L level] [--noreport] [directory ...]
```

| Option | Bedeutung |
|---|---|
| `-a` | alle Dateien (auch mit führendem Punkt) |
| `-d` | nur Verzeichnisse |
| `-f` | vollen Pfad jedes Eintrags ausgeben |
| `-h` | Größen menschenlesbar (schließt -s ein) |
| `-i` | keine Einrückungslinien |
| `-L Ebene` | nur bis Ebene Verzeichnisse tief |
| `-r` | umgekehrt alphabetisch sortieren |
| `-s` | Größe in Bytes jeder Datei |
| `-t` | nach Änderungszeit sortieren |
| `--noreport` | Zusammenfassung am Ende weglassen |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Am Ende steht die Zahl der Verzeichnisse und Dateien.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
