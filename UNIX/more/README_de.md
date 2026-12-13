# more

`more` zeigt Dateien oder gepipte Ausgaben seitenweise im Terminal an.

## Aufruf

```
more [-n zeilen] [datei ...]
```

- `-n N`: Bildschirmhöhe in Zeilen (Standard 23 oder `$LINES - 1`)
- `-?`: Hilfe anzeigen

## Tasten

- `Leertaste`: nächste Seite
- `Enter`: nächste Zeile
- `d`: halbe Seite weiter
- `q`: beenden

## Beispiele

```
more /dd/SYS/MAN/DE/dir.1
man dir | more
md /dd/SYS/MAN/DE/dir.1 | more
```
