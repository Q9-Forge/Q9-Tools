# Qversion

English version: [README.md](README.md)

`Qversion` ist das UNIX-`version` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `version`, die Moduldatei `Qversion`.

Gibt Systeminformationen aus (wie `uname`); ohne Option alles.

## Aufruf

```
version [-amnrsv]
```

| Option | Bedeutung |
|---|---|
| `-a` | alle Angaben |
| `-m` | Maschine (CPU-Familie) |
| `-n` | Netzwerk-Hostname |
| `-r` | Kernel-Release (Edition.Revision des Kernel-Moduls) |
| `-s` | Name des Betriebssystems |
| `-v` | Systemversion (Edition des Init-Moduls) |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
