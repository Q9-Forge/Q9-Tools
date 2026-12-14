# iso2kr

Wandelt ISO-/ANSI-C-Funktionsdefinitionen in traditionelle K&R-Syntax um.

## Aufruf

```text
iso2kr [<opts>] <input.c> [<output.c>]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `--varargs` | Aus Kompatibilitätsgründen akzeptiert (`...` wird immer in `va_alist` / `va_dcl` umgewandelt) |
| `-?`, `-h`, `--help` | Aufrufhilfe anzeigen |

## Beschreibung

`iso2kr` wandelt ISO-/ANSI-C-Funktionsdefinitionen in traditionelle K&R-Definitionen für Compiler um, die keine ANSI-Parameterlisten unterstützen. Das Werkzeug basiert auf `ansi2knr`.

Wird `<output.c>` angegeben, schreibt `iso2kr` den konvertierten Quelltext in diese Datei; ein Überschreiben von `<input.c>` wird verweigert. Fehlt `<output.c>`, wird das Ergebnis auf die Standardausgabe geschrieben.

Es handelt sich um einen heuristischen zeilenbasierten Konverter:

- Er erkennt gängige Funktionsdefinitionen mit Rückgabetyp und Funktionsnamen am Zeilenanfang, sowohl mit `{` in derselben Zeile als auch in der nächsten Zeile.
- Funktionsprototypen in Header-Dateien, `//`-Kommentare sowie neuere C99-Sprachmerkmale werden nicht umgewandelt.

## Beispiele

```text
iso2kr input.c output.c
iso2kr input.c
```
