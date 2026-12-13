# Qunlink

Q9-Befehl `unlink` zum Freigeben gelinkter Module im Speicher (`F$UnLink`).
Der Modulname ist `unlink`, die erzeugte Ausgabedatei heißt `Qunlink`.

Verwendet `_os_link()` und `_os_unlink()` und unterstützt `-f`, `-z`,
`-z=<path>` und `-?`.

Auf ARM64 baut derselbe Quellcode `/dd/CMDS/unlink`. Er ruft den nativen
namensbasierten Entlade-Adapter auf, um eine gehaltene Referenz pro Name
freizugeben, ohne einen temporären Link hinzuzufügen. Mehrere Namen, `-?`,
`-z` und `-z=file` werden unterstützt; `-f` wird ausdrücklich abgelehnt.
Laufende Prozesse behalten ihre eigenen Modul-Links. Fehlende Listendateien
melden einen Fehler.
