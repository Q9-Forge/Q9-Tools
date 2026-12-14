# sleep

Ausführung für eine angegebene Dauer oder bis zum Eintreffen eines Signals anhalten.

## Aufruf

```text
sleep [<opts>] [<count>] [<opts>]
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `-s` | `<count>` als Sekunden statt als System-Clock-Ticks interpretieren (maximal `8388607`). |
| `-?` | Aufrufsyntax und Optionen anzeigen. |

## Beschreibung

`sleep` pausiert den aktuellen Prozess für `<count>` Q9-Systemticks (bzw. Sekunden bei Angabe von `-s`). Wird `<count>` weggelassen oder `0` übergeben, wartet der Prozess unbegrenzt, bis ein Signal eintrifft.

## Beispiele

```text
sleep 100
sleep -s 5
sleep 0
```
