# uniq

Filtert aufeinanderfolgende gleiche Zeilen.

## Aufruf

```
uniq [-c|-d|-u] [-i] [-f N] [-s N] [-w N] [Eingabe [Ausgabe]]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-c` | Jeder Zeile die Anzahl ihres Vorkommens voranstellen |
| `-d` | Nur mehrfach vorkommende Zeilen ausgeben (einmal je Gruppe) |
| `-u` | Nur einmalig vorkommende Zeilen ausgeben |
| `-i` | Groß- und Kleinschreibung beim Vergleich ignorieren |
| `-f N` | Die ersten `N` durch Leerraum getrennten Felder überspringen |
| `-s N` | Die ersten `N` Zeichen überspringen |
| `-w N` | Höchstens `N` Zeichen pro Zeile vergleichen |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Liest `Eingabe` (oder die Standardeingabe bei `-` bzw. fehlendem Argument),
fasst unmittelbar aufeinanderfolgende gleiche Zeilen zusammen und schreibt das
Ergebnis nach `Ausgabe` (oder auf die Standardausgabe).

## Beispiele

```
uniq namen.txt
uniq -c sortiert.log
uniq -i -d eingabe.txt ausgabe.txt
```
