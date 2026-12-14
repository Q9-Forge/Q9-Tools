# procs

Zeigt die Tabelle der aktiven Prozesse und deren Zustand an.

## Aufruf

```
procs [<opts>] [<pids>]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-a` | Zweite Tabelle mit Zählern anzeigen (`Aging`, `F$calls`, `I$calls`, `Last`, `Read`, `Written`, `Module & I/O`). |
| `-b` | Beide Tabellen anzeigen (auf 68k zwei Zeilen je Prozess). |
| `-e` | Prozesse aller Besitzer einbeziehen (auf 68k; alle Prozesse auf nativen Zielen). |
| `-x` | Erweiterte Benutzer-/System-Tick- und Verdrängungszähler anzeigen (nur native Laufzeit). |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`procs` listet aktive Prozesse mit `Id`, `PId`, `Grp.Usr`, `Prior`, `MemSiz`, `Sig`, `S` (Zustand: `*` läuft, `a` bereit, `w` wartet, `s` schläft, `z` beendet/nicht abgeholt), `CPU Time`, `Age` und `Module & I/O` auf. Optionen lassen sich kombinieren (z. B. `-ae`), und optionale numerische `<pids>` filtern die Ausgabe auf bestimmte Prozesse. Auf 68k beginnt die Liste bei Prozess 2, sofern Prozess 1 nicht ausdrücklich angegeben wird, und `-e` zeigt auch Prozesse anderer Besitzer; auf gemeinsamen nativen Laufzeiten (ARM64, Xtensa, x86) erscheinen nicht verfügbare Scheduler-Felder als `-`.

## Beispiele

```
procs
procs -ae
procs -b 2 5
procs -x
```
