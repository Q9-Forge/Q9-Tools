# date

Zeigt das aktuelle Systemdatum und die Uhrzeit an.

## Aufruf

```text
date [<opts>]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-m` | Nur die 24-Stunden-Uhrzeit (`HH:MM:SS`) anzeigen |
| `-j` | Julianisches Datum und Sekunden seit Mitternacht anzeigen |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`date` liest die Q9-Systemuhr und gibt das aktuelle lokale Datum samt Uhrzeit aus. Mit `-m` wird ausschließlich die 24-Stunden-Zeit (`HH:MM:SS`) ausgegeben. Mit `-j` werden die julianische Tagesnummer und die Sekunden seit Mitternacht angezeigt. `-m` und `-j` können nicht kombiniert werden.

## Beispiele

```text
date
date -m
date -j
```
