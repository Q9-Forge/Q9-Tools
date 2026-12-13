# iso2kr

`iso2kr` wandelt einige ISO-C-Funktionsdefinitionen in traditionelle
K&R-Definitionen um. Es basiert auf dem historischen Programm `ansi2knr`.

## Erstellung

Verwenden Sie in diesem Verzeichnis das `qmake`-Werkzeug des SDKs:

```sh
qmake all
```

Die Host-Builds werden in die Verzeichnisse `macOS/.../CMDS` des ausgewählten SDKs geschrieben.

## Verwendung

```sh
iso2kr input.c output.c
```

Ohne Ausgabedateinamen wird der konvertierte Quelltext auf die Standardausgabe geschrieben:

```sh
iso2kr input.c
```

Die Eingabedatei wird nicht verändert, wenn eine separate Ausgabedatei angegeben wird.

## Einschränkungen

- Dies ist ein heuristischer Konverter für Funktionsdefinitionen. Er konvertiert
  keine Funktionsprototypen in Header-Dateien.
- Er erkennt gängige Definitionen mit dem Funktionsnamen am Zeilenanfang,
  einschließlich `int name(...) {` sowie Definitionen mit `{` in der nächsten Zeile.
- Er übersetzt keine andere neuere C-Syntax, wie `//`-Kommentare oder
  C99-Sprachmerkmale. Überprüfen und kompilieren Sie konvertierten Code mit
  dem vorgesehenen Zielcompiler.
- Der Quelltext enthält seinen ursprünglichen Lizenztext. Behalten Sie ihn bei
  einer Weiterverbreitung des Konverters beim Quelltext.
