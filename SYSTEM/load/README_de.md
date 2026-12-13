# Qload

Q9-Befehl `load` zum Laden von Modulen in den Speicher (`F$Load`).
Die erzeugte Ausgabedatei heißt `Qload`, der Modulname im Header lautet `load`.

Der ARM64-Build verwendet denselben Quelltext und installiert ein ausführbares
Modul `load` in `/dd/CMDS`. Auf dieser Portierung steht `-d` für das aktuelle
Datenverzeichnis; `-d=path` wählt ein explizites Präfix. `-l`, `-i`, `-z`,
`-z=file`, mehrere Dateinamen und Shell-Quoting werden unterstützt. `-s` fordert
Sticky-Residenz an; Module bleiben bei null Verknüpfungen erhalten, bis ein
zusätzliches unlink oder eine Freigabe unter Speicherdruck inaktiver Gruppen
erfolgt. Das effektive Sticky-Attribut ist Verzeichnis-Metadatum; die
Quelldateien der Module bleiben unverändert. Speicherfarben werden abgewiesen.
Der ARM64-Adapter behält geladene Module nach Beendigung des Programms bei;
`unlink` gibt diese residenten Referenzen frei. `load` selbst läuft als
gewöhnlicher Befehl.
