# uptime

Zeigt an, wie lange das System bereits läuft.

## Aufruf

```
uptime [-ps]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-p` | Laufzeit in ausgeschriebener, lesbarer Form ausgeben |
| `-s` | Startzeitpunkt des Systems im Format `yyyy-mm-dd HH:MM:SS` |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Gibt die aktuelle Uhrzeit, die Systemlaufzeit, die Zahl der angemeldeten
Benutzer und die Prozessanzahl aus. Da Q9 keinen Lastdurchschnitt führt, wird
statt `load average` die Anzahl der Prozesse angezeigt. Der Systemstart
entspricht dem Startzeitpunkt des ältesten Prozesses.

## Beispiele

```
uptime
uptime -p
uptime -s
```
