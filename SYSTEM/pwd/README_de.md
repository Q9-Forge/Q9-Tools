# pwd (natives ARM64)

`pwd` gibt das aktuelle Datenverzeichnis des aufrufenden Prozesses aus; `pwd -x`
gibt sein aktuelles Ausführungsverzeichnis aus. Beide werden beim Fork vererbt.
Dieser Befehl fragt den IOMan über den nativen Verzeichnis-Snapshot-Adapter ab.
Er leitet keinen Pfadnamen aus dem Host-Zustand ab. Verwenden Sie die
Shell-Builtins `chd path` und `chx path`, um die Verzeichnisse der Shell zu
ändern; ein Kindprozess kann die Werte seines Elternprozesses nicht ändern.
