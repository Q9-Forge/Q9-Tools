# calendar

Gibt Einträge einer Kalenderdatei für heute und morgen aus.

## Aufruf

```
calendar [-A Zahl] [-B Zahl] [-f Datei] [-t [[[cc]yy]mm]dd]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-A Zahl` | Heute und die nächsten `Zahl` Tage anzeigen (Standard `1`, freitags `3`) |
| `-B Zahl` | Zusätzlich die vorigen `Zahl` Tage anzeigen |
| `-f Datei` | Kalenderdatei (Standard: `./calendar`, sonst `$HOME/calendar`) |
| `-t Datum` | Datum für heute vorgeben (`[[[cc]yy]mm]dd`) |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Liest eine Erinnerungsdatei und gibt alle Zeilen aus, deren Datum am
Zeilenanfang im gewählten Zeitfenster liegt. Standardmäßig umfasst dies heute
und morgen, freitags bis einschließlich Montag. Erkannte Datumsformate am
Zeilenanfang sind `Dec 8`, `December 8`, `8 Dec`, `12/8` sowie `* 8` (jeden Monat).

## Beispiele

```
calendar
calendar -A 7 -f /dd/USR/notes/calendar
calendar -t 20261224
```
