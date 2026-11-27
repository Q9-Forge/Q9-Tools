# Qdel

Löscht Dateien im Q9-System. Der Modulname ist `del`, die erzeugte Moduldatei
heißt `Qdel`.

Unterstützt werden `-?`, `-f`, `-p`, `-q`, `-x`, `-z` und `-z=<path>`. Das
Löschen erfolgt über `unlinkx()`.
