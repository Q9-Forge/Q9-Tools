# kr2iso

Wandelt K&R-C-Funktionsdefinitionen in ISO-/ANSI-C-Syntax um.

## Aufruf

```text
kr2iso [<opts>] <input.c> [<output.c>]
kr2iso <input.c> -o <output.c>
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-o <output.c>` | Konvertierten Quelltext nach `<output.c>` statt auf die Standardausgabe schreiben |
| `-?`, `-h`, `--help` | Aufrufhilfe anzeigen |

## Beschreibung

`kr2iso` wandelt Funktionsdefinitionen nach Kernighan & Ritchie (K&R) in moderne ISO-/ANSI-C-Funktionsköpfe um, indem die Parameterdeklarationen in die geklammerte Parameterliste übernommen werden.

Ohne Angabe von `<output.c>` wird das Ergebnis auf die Standardausgabe geschrieben. Wird eine Ausgabedatei angegeben (positionell oder mit `-o`), schreibt `kr2iso` das Ergebnis dorthin und verweigert ein Überschreiben von `<input.c>`. Funktionsrümpfe und Kommentare bleiben unverändert erhalten.

## Beispiele

```text
kr2iso legacy.c modern.c
kr2iso legacy.c -o modern.c
kr2iso legacy.c
```
