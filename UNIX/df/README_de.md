# Qdf

English version: [README.md](README.md)

`Qdf` ist das UNIX-`df` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `df`, die Moduldatei `Qdf`.

Zeigt Größe, Belegung und freien Platz der RBF-Datenträger.

## Aufruf

```
df [-hkPT] [file ...]
```

| Option | Bedeutung |
|---|---|
| `-h` | Größen menschenlesbar (z. B. 1K 234M 2G) |
| `-k` | Größen in 1K-Blöcken (Standard) |
| `-P` | POSIX-Ausgabeformat |
| `-T` | Dateisystemtyp anzeigen |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Ohne Argument werden alle angemeldeten RBF-Geräte gezeigt, mit Datei das Gerät, auf dem sie
liegt. Größen aus Sektor 0 und der Belegungstabelle des Rohgeräts (wie `free`). Gerätenamen,
die auf denselben Datenträger zeigen (z. B. `/dd` und `/c0`), erscheinen jeweils einzeln.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
