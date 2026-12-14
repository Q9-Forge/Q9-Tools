# tr

Zeichen in Textströmen übersetzen, löschen oder zusammenfassen.

## Aufruf

```text
tr [<opts>] <str1> [<str2>] [<path1>] [<path2>] [<opts>]
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `-d` | Zeichen aus `<str1>` löschen statt sie zu übersetzen. |
| `-c` | Komplementmenge von `<str1>` verwenden. |
| `-v` | Synonym für `-c`. |
| `-s` | Aufeinanderfolgende gleiche Ausgabezeichen aus `<str2>` zusammenfassen. |
| `-z` | Eingabedateinamen zeilenweise von der Standardeingabe lesen. |
| `-z=<path>` | Eingabedateinamen zeilenweise aus `<path>` lesen. |
| `-?` | Aufrufsyntax und Optionen anzeigen. |

## Beschreibung

`tr` kopiert Zeichen von `<path1>` (oder der Standardeingabe) nach `<path2>` (oder auf die Standardausgabe) und ersetzt jedes Zeichen aus `<str1>` durch das Zeichen an derselben Position in `<str2>`. Ist `<str2>` kürzer als `<str1>`, wird das letzte Zeichen von `<str2>` für weitere Positionen wiederholt.

Mit `-d` werden passende Zeichen entfernt und `<str2>` entfällt. Mit `-c` oder `-v` wird die Auswahl auf alle Zeichen umgekehrt, die nicht in `<str1>` enthalten sind.

## Beispiele

```text
tr abc ABC < input.txt
tr -d " \t" input.txt output.txt
tr -s " " "_" < spaced.txt
tr -c -d "0123456789\n" < data.txt
```
