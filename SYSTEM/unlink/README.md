# Qunlink

Q9-Befehl `unlink` zum Freigeben gelinkter Module im Speicher (`F$UnLink`).
Der Modulname ist `unlink`, die erzeugte Ausgabedatei heißt `Qunlink`.

Verwendet `_os_link()` und `_os_unlink()` und unterstützt `-f`, `-z`,
`-z=<path>` und `-?`.

On ARM64 this same source builds `/dd/CMDS/unlink`. It calls the native
name-based unload adapter to release one retained reference per name, without
adding a temporary link. Multiple names, `-?`, `-z` and `-z=file` are supported;
`-f` is explicitly rejected. Running processes retain their own module links.
Missing list files report an error.
