# Qcount

Zählt Zeilen, Wörter und Zeichen in Dateien. Der Modulname ist `count`, die
erzeugte Moduldatei heißt `Qcount`.

Unterstützt werden Zeilen-, Wort- und Zeichenzählung mit `-l`, `-w`, `-c`,
kombinierte Ausgabe mit `-b`, die Gruppierung über `-d[=]<n>`, sowie
Dateilisten über `-z` und `-z=<path>`.

With no file operands and no `-z` list, `count` reads standard input. This supports
pipelines such as `echo hello ! count -l`; `-z` continues to interpret stdin as
a list of filenames.
