# Qps

English version: [README.md](README.md)

`Qps` ist das UNIX-`ps` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `ps`, die Moduldatei `Qps`.

Momentaufnahme der laufenden Prozesse.

## Aufruf

```
ps [-aAefl] [-p pid,...] [-t tty,...] [-u user,...] [--no-headers]
ps [aux]
```

| Option | Bedeutung |
|---|---|
| `-A, -e` | alle Prozesse |
| `-a` | alle Prozesse mit Terminal |
| `-f` | volles Format (UID PID PPID C STIME TTY TIME CMD) |
| `-l` | langes Format (S UID PID PPID PRI SZ TTY TIME CMD) |
| `-p Liste` | nach Prozessnummer |
| `-t Liste` | nach Terminal |
| `-u Liste` | nach Benutzername oder Gruppe.Benutzer |
| `a` | BSD: alle Prozesse mit Terminal |
| `u` | BSD: benutzerorientiertes Format |
| `x` | BSD: auch Prozesse ohne Terminal |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Standard: Prozesse des Aufrufers am selben Terminal. SZ und MEM sind der Speicher des Prozesses
in KiB; C ist immer 0, CMD der Name des Primärmoduls (Q9 speichert keine Argumente im
Prozessdeskriptor). `--no-headers` lässt die Kopfzeile weg.

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
