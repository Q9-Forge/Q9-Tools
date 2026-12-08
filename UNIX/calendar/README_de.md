# Qcalendar

English version: [README.md](README.md)

`Qcalendar` ist das UNIX-`calendar` für Q9, Teil der Gruppe [UNIX](../README_de.md). Das Modul
heißt `calendar`, die Moduldatei `Qcalendar`.

Erinnerungsdienst: gibt die Zeilen der Kalenderdatei für heute und morgen aus (freitags bis Montag).

## Aufruf

```
calendar [-A num] [-B num] [-f file] [-t [[[cc]yy]mm]dd]
```

| Option | Bedeutung |
|---|---|
| `-A Zahl` | Zeilen von heute und den nächsten Zahl Tagen (Standard 1, freitags 3) |
| `-B Zahl` | auch Zeilen der vorigen Zahl Tage |
| `-f Datei` | Kalenderdatei (Standard: ./calendar, sonst $HOME/calendar) |
| `-t Datum` | so tun, als wäre heute Datum ([[[cc]yy]mm]dd) |
| `-?` | Kurzbeschreibung und Optionen anzeigen |

## Hinweise

Erkannte Datumsangaben am Zeilenanfang: `Dec 8`, `December 8`, `8 Dec`, `12/8`, `* 8` (jeden
Monat).

## Build

Gebaut wird mit `qmake -P AQQ` im Wurzelverzeichnis von Q9-Tools oder in diesem
Verzeichnis; das Modul landet im `$(TARGET_OUTPUT_DIR)` des Profils (68k).
