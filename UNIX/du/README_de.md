# Qdu

English version: [README.md](README.md)

`Qdu` ist das UNIX-`du` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `du`, die Moduldatei `Qdu`.

Fasst die Belegung von Dateien und Verzeichnisbäumen zusammen.

## Aufruf

```
du [-abchks] [-d N] [file ...]
```

| Option | Bedeutung |
|---|---|
| `-a` | auch einzelne Dateien ausgeben, nicht nur Verzeichnisse |
| `-b` | scheinbare Größe in Bytes (Dateilängen statt Sektoren) |
| `-c` | Gesamtsumme ausgeben |
| `-d N` | Verzeichnisse nur bis N Ebenen unter dem Argument ausgeben |
| `-h` | Größen menschenlesbar |
| `-k` | Größen in KiB (Standard) |
| `-s` | nur eine Summe je Argument |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Die Belegung ist die Dateilänge, aufgerundet auf 256-Byte-Sektoren.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
