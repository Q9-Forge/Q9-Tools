# Qlink

Q9-Befehl `link` zum Verknüpfen residenter Module im Speicher (`F$Link`).
Die erzeugte Ausgabedatei heißt `Qlink`, der Modulname im Header lautet `link`.

Auf ARM64 baut derselbe Quelltext `/dd/CMDS/link`. Er durchsucht nur
residente Module und behält jede erfolgreiche Verknüpfung nach Beendigung des
Programms bei; `unlink` gibt sie wieder frei. Mehrere Namen, `-?`, `-z` und
`-z=file` werden unterstützt.
