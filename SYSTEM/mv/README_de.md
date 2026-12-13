# Qmv

Q9-Befehl `mv` zum Verschieben oder Umbenennen einer Quelle auf ein Ziel.
Zunächst wird `rename()` verwendet. Wenn das nicht möglich ist, kopiert `Qmv`
die Datei, vergleicht den vollständigen Inhalt und löscht die Quelle erst nach
erfolgreicher Prüfung. Damit wird auch das Verschieben über Gerätegrenzen
hinweg unterstützt.
