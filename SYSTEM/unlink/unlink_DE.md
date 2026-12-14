# unlink

Link-Zähler verringern und residente Module aus dem Speicher freigeben.

## Aufruf

```text
unlink [<opts>] {<modnames> [<opts>]}
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `-f` | Entfernen des Moduls erzwingen (auf ARM64 nicht unterstützt). |
| `-z` | Modulnamen zeilenweise von der Standardeingabe lesen. |
| `-z=<path>` | Modulnamen zeilenweise aus `<path>` lesen. |
| `-?` | Aufrufsyntax und Optionen anzeigen. |

## Beschreibung

`unlink` gibt für jedes angegebene Modul im Speicher eine gehaltene Referenz frei. Auf Q9-OS-Zielen linkt der Befehl das Modul und ruft `_os_unlink()` auf. Auf ARM64 nutzt er den nativen namensbasierten Entlade-Adapter, um eine gehaltene Referenz pro Name ohne temporären Link freizugeben; `-f` wird dort abgelehnt. Laufende Prozesse behalten ihre eigenen Modul-Links.

## Beispiele

```text
unlink mymod
unlink mod1 mod2
unlink -z=modules.txt
```
