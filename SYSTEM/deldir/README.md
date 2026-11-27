# Qdeldir

Löscht Verzeichnisse im Q9-System. Der Modulname ist `deldir`, die erzeugte
Moduldatei heißt `Qdeldir`.

Verwendet `_os_delete(..., FAM_DIR)` für die Verzeichnislöschung und
unterstützt `-x`, `-e`, `-z`, `-z=<path>` und `-?`. Rekursives Löschen und das
physische Überschreiben der belegten Sektoren sind noch offen.
