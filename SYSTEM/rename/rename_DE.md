# rename

Datei oder Verzeichnis umbenennen.

## Aufruf

```text
rename [<opts>] <path> <name> [<opts>]
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `-x` | Aus Kompatibilitätsgründen akzeptiert (Ausführungsverzeichnis-Option; ohne Auswirkung). |
| `-?` | Aufrufsyntax und Optionen anzeigen. |

## Beschreibung

`rename` ändert den Namen der durch `<path>` angegebenen Datei oder des Verzeichnisses in `<name>`. Es müssen genau zwei Pfadargumente (alter Pfad und neuer Name) angegeben werden.

## Beispiele

```text
rename oldname.txt newname.txt
rename /dd/tmp/draft /dd/tmp/final
```
