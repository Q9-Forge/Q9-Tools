# Quptime

English version: [README.md](README.md)

`Quptime` ist das UNIX-`uptime` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `uptime`, die Moduldatei `Quptime`.

Zeigt, wie lange das System läuft.

## Aufruf

```
uptime [-ps]
```

| Option | Bedeutung |
|---|---|
| `-p` | Laufzeit in ausgeschriebener Form |
| `-s` | System läuft seit (yyyy-mm-dd HH:MM:SS) |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Q9 führt keinen Lastdurchschnitt: statt `load average` steht die Zahl der Prozesse. Der
Systemstart ist der Start des ältesten Prozesses.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
