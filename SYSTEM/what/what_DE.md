# what

Eingebettete `@(#)`-Versionskennungen aus Dateien auslesen.

## Aufruf

```text
what [<opts>] <file> {[<file>] [<opts>]}
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `-s` | Suche pro Datei nach dem ersten Treffer beenden. |
| `-?` | Aufrufsyntax und Optionen anzeigen. |

## Beschreibung

`what` durchsucht jede angegebene Datei nach `@(#)`-Markierungen und gibt den darauffolgenden Text bis zu `"`, `>`, einem NUL-Byte oder maximal 255 Zeichen aus.

## Beispiele

```text
what myprog
what -s /dd/cmds/shell /dd/cmds/dir
```
