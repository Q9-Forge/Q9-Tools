# qsort

Zeilen aus Textdateien oder der Standardeingabe im Speicher sortieren.

## Aufruf

```text
qsort [<opts>] {<file> [<opts>]}
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `-f=<num>` | Nach Feld `<num>` (ab 1 gezählt) statt nach der ganzen Zeile sortieren. |
| `-c=<char>` | `<char>` als Feldtrennzeichen verwenden (Standard ist Leerzeichen). |
| `-z` | Eingabedateinamen zeilenweise von der Standardeingabe lesen. |
| `-z=<path>` | Eingabedateinamen zeilenweise aus `<path>` lesen. |
| `-?` | Aufrufsyntax und Optionen anzeigen. |

## Beschreibung

`qsort` liest Zeilen aus den angegebenen Dateien (oder von der Standardeingabe, wenn weder Dateien noch eine `-z`-Liste angegeben sind), sortiert sie im Speicher aufsteigend lexikografisch und schreibt das Ergebnis auf die Standardausgabe.

Pro Aufruf können maximal 2048 Zeilen sortiert werden. Ist `-f=<num>` angegeben, erfolgt der Vergleich anhand des gewählten Feldes, getrennt durch das mit `-c` festgelegte Trennzeichen.

## Beispiele

```text
qsort names.txt
qsort -f=2 -c=: /dd/sys/passwd
qsort -z=filelist.txt
```
