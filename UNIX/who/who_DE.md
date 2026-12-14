# who

Zeigt an, welche Benutzer aktuell angemeldet sind.

## Aufruf

```
who [-bHmqsu] [am i]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-b` | Zeitpunkt des letzten Systemstarts ausgeben |
| `-H` | Spaltenüberschriften über der Ausgabe anzeigen |
| `-m` | Nur das eigene Terminal des Aufrufers anzeigen (wie `am i`) |
| `-q` | Alle Anmeldenamen und die Gesamtzahl ausgeben |
| `-s` | Nur Name, Terminal und Anmeldezeit ausgeben (Standard) |
| `-u` | Prozessnummer (PID) der jeweiligen Anmelde-Shell ausgeben |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Listet aktive Benutzersitzungen auf. Da Q9 keine Anmeldeprotokolle führt, gilt
eine Shell an einem Terminal, deren Elternprozess keine Shell am selben
Terminal ist, als Sitzung; ihre Startzeit wird als Anmeldezeit ausgegeben.

## Beispiele

```
who
who -Hu
who am i
who -b
```
