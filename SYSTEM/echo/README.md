# Qecho

Gibt Text auf der Standardausgabe aus. Der Modulname ist `echo`, die erzeugte
Moduldatei heißt `Qecho`.

Schreibt die Wörter der Kommandozeile, durch Leerzeichen getrennt, nach
`stdout` und schließt mit einem Zeilenende (CR) ab. Optionen dürfen an
beliebiger Stelle stehen.

| Option | Wirkung |
|---|---|
| `-n` | jedes Wort in eine eigene Zeile |
| `-r` | kein Zeilenende nach dem Text |
| `-z` | Text zeilenweise aus `stdin` lesen |
| `-z=<datei>` | Text zeilenweise aus `<datei>` lesen |
| `-?` | Hilfe |

Mit `-z` zählt jede gelesene Zeile wie ein Wort, `-n` und `-r` wirken also
genauso.
