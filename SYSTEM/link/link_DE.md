# link

Erhöht den Verknüpfungszähler bereits im Speicher befindlicher Module.

## Aufruf

```
link [<opts>] {<modname> [<opts>]}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-z` | Modulnamen zeilenweise von der Standardeingabe lesen. |
| `-z=<path>` | Modulnamen zeilenweise aus der Datei `<path>` lesen. |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`link` durchsucht ausschließlich bereits im Speicher residente Module und erhöht deren Verknüpfungszähler (`F$Link`). Jede erfolgreiche Verknüpfung bleibt nach dem Beenden von `link` erhalten; mit `unlink` wird die Referenz wieder freigegeben. Es können mehrere Modulnamen auf der Kommandozeile oder über `-z` angegeben werden.

## Beispiele

```
link shell
link -z=modules.txt
```
