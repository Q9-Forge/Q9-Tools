# devs

Zeigt die Gerätetabelle des Q9-Systems an.

## Aufruf

```text
devs [<opts>]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-a` | Auch unbenutzte Deskriptoren und Selektoren anzeigen (native Ziele mit Gerätebericht) |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`devs` listet Einträge der System-Gerätetabelle auf, ohne die gemeldeten Geräte selbst zu öffnen.

Auf nativen Zielen mit Gerätebericht (`ARM64`, `x86`, `Xtensa`) zeigt `devs` initialisierte Geräte mit den Spalten `Device`, `Driver`, `Manager`, `Paths`, `Refs`, `Attach` und `Status` (`Active`, `Idle` oder `Selector`). Mit `-a` werden auch inaktive Deskriptoren sowie Selektoren wie `/w` einbezogen.

Auf 68k liest `devs` die Gerätetabelle über die Systemglobalen und kopiert die Modulnamen von Deskriptor, Treiber und Dateimanager aus dem Systemspeicher, um `Device`, `Driver`, `File Mgr`, `Data Ptr` und `Links` für alle belegten Einträge auszugeben.

## Beispiele

```text
devs
devs -a
devs >/w2
```
