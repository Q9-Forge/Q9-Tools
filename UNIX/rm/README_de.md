# Qrm

English version: [README.md](README.md)

`Qrm` ist das UNIX-`rm` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `rm`, die Moduldatei `Qrm`.

Entfernt Dateien oder Verzeichnisse.

## Aufruf

```
rm [-dfiRrv] file ...
```

| Option | Bedeutung |
|---|---|
| `-d` | leere Verzeichnisse entfernen |
| `-f` | nicht vorhandene Dateien ignorieren, nie fragen |
| `-i` | vor jedem Entfernen fragen |
| `-r` | Verzeichnisse samt Inhalt rekursiv entfernen (auch -R) |
| `-v` | jede Aktion melden |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

`.` und `..` werden nie entfernt. Ein Verzeichnis wird wie bei `deldir` entfernt
(Verzeichnisattribut löschen, dann löschen).

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
