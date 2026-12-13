# Qcount

Zählt Zeilen, Wörter und Zeichen in Dateien. Der Modulname ist `count`, die
erzeugte Moduldatei heißt `Qcount`.

Unterstützt werden Zeilen-, Wort- und Zeichenzählung mit `-l`, `-w`, `-c`,
kombinierte Ausgabe mit `-b`, die Gruppierung über `-d[=]<n>`, sowie
Dateilisten über `-z` und `-z=<path>`.

Ohne Dateioperanden und ohne `-z`-Liste liest `count` von der Standardeingabe.
Dies unterstützt Pipelines wie `echo hello ! count -l`; `-z` interpretiert
stdin weiterhin als Liste von Dateinamen.
