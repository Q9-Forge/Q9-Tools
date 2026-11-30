# Qdeldir

Löscht Verzeichnisse im Q9-System. Der Modulname ist `deldir`, die erzeugte
Moduldatei heißt `Qdeldir`.

Verwendet `_os_delete(..., FAM_DIR)` für die Verzeichnislöschung und
unterstützt `-x`, `-e`, `-z`, `-z=<path>` und `-?`. Rekursives Löschen und das
physische Überschreiben der belegten Sektoren sind noch offen.


The native ARM64 port prompts with Delete/List/Quit and recursively removes
contents after confirmation. `-x` selects the execution directory. `-z=file`
reads directory names from a file and confirmations from stdin; `-z` shares
stdin for names and answers. EOF or Quit stops. Device roots, directory
symlinks, malformed or full 29-byte directory names and paths beyond 24
levels are refused. Errors can leave earlier children deleted; the current
parent is preserved. The `-e` option does not overwrite sectors.
