# display

Schreibt als Hexadezimalwerte angegebene Rohbytes auf die Standardausgabe.

## Aufruf

```text
display <hex> [<hex> ...]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| *(keine)* | Dieser Befehl hat keine Optionen |

## Beschreibung

`display` liest durch Leerzeichen oder Tabulatoren getrennte Hexadezimalwerte (jeweils 1 oder 2 Hex-Ziffern, optional mit vorangestelltem `$`, maximal 256 Bytes insgesamt) und schreibt die daraus erzeugten Rohbytes direkt über `I$Write` auf die Standardausgabe.

Im Gegensatz zu `echo` bleiben alle Binärwerte einschließlich `NUL` (`00`) und Carriage Return (`0D`) unverändert erhalten, und es wird kein Zeilenende angehängt. Dadurch eignet sich `display` besonders zum Senden von Terminal-Steuer- oder Escape-Sequenzen.

## Beispiele

```text
display 1b 5b 32 4a
display $0d $0a
display 48 65 6c 6c 6f 0d
```
