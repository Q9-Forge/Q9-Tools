# Qdeldir

Löscht Verzeichnisse im Q9-System. Der Modulname ist `deldir`, die erzeugte
Moduldatei heißt `Qdeldir`.

Verwendet `_os_delete(..., FAM_DIR)` für die Verzeichnislöschung und
unterstützt `-x`, `-e`, `-z`, `-z=<path>` und `-?`. Rekursives Löschen und das
physische Überschreiben der belegten Sektoren sind noch offen.


Die native ARM64-Portierung fragt mit Delete/List/Quit nach und entfernt Inhalte
nach Bestätigung rekursiv. `-x` wählt das Ausführungsverzeichnis aus. `-z=file`
liest Verzeichnisnamen aus einer Datei und Bestätigungen von stdin; `-z` nutzt
stdin gemeinsam für Namen und Antworten. EOF oder Quit beendet den Vorgang.
Geräte-Wurzelverzeichnisse, Verzeichnis-Symlinks, fehlerhafte oder volle
29-Byte-Verzeichnisnamen sowie Pfade mit mehr als 24 Ebenen werden abgewiesen.
Bei Fehlern können zuvor bearbeitete Unterelemente bereits gelöscht sein; das
aktuelle übergeordnete Verzeichnis bleibt erhalten. Die Option `-e` überschreibt
keine Sektoren.
