# echo

Gibt Text von der Befehlszeile, der Standardeingabe oder aus einer Datei auf der Standardausgabe aus.

## Aufruf

```text
echo [<opts>] [<text>]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-n` | Jedes Wort (bzw. jede Eingabezeile) in eine eigene Zeile schreiben |
| `-r` | Kein abschließendes Zeilenende (`CR`) nach dem Text ausgeben |
| `-z` | Text zeilenweise von der Standardeingabe lesen |
| `-z=<file>` | Text zeilenweise aus `<file>` lesen |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`echo` schreibt die Textargumente der Befehlszeile durch Leerzeichen getrennt auf die Standardausgabe und schließt mit einem Carriage Return (`CR`) ab. Optionen dürfen an beliebiger Stelle auf der Befehlszeile stehen.

Bei `-z` oder `-z=<file>` werden Zeilen von der Standardeingabe bzw. aus `<file>` ohne ihre ursprünglichen Zeilenenden eingelesen; jede gelesene Zeile zählt dabei als ein Wort, sodass `-n` und `-r` genauso wirken wie bei Befehlszeilenwörtern.

## Beispiele

```text
echo Hallo Welt
echo -n eins zwei drei
echo -r Eingabe:
echo -z=banner.txt
```
