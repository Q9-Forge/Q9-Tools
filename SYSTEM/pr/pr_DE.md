# pr

Formatiert Textdateien seitenweise mit Seitenüberschriften und gibt sie aus.

## Aufruf

```
pr [<opts>] {<path> [<opts>]}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-t` | Seitenkopfzeilen (`Page <n>` und benutzerdefinierten Titel) weglassen. |
| `-f` | Seitenvorschubzeichen zwischen Seiten weglassen. |
| `-p=<num>` | Zeilen pro Seite festlegen (Standard: `66`; `0` deaktiviert die Seitenaufteilung). |
| `-u=<title>` | `<title>` unter der Seitennummer in jeder Seitenüberschrift ausgeben. |
| `-z` | Dateinamen zeilenweise von der Standardeingabe lesen. |
| `-z=<path>` | Dateinamen zeilenweise aus `<path>` lesen. |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`pr` liest eine oder mehrere Textdateien und gibt sie seitenweise auf die Standardausgabe aus. Standardmäßig beginnt jede Seite mit einer Seitennummer und nach jeweils 66 Zeilen folgt ein Seitenvorschub. Seitenlänge, Kopfzeilen, Titel und Seitenvorschub lassen sich über Optionen steuern; Dateilisten können über `-z` eingelesen werden.

## Beispiele

```
pr notes.txt
pr -p=40 -u="System Log" /dd/log.txt
pr -t -f -z=files.txt
```
