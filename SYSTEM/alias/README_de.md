# alias

Führen Sie `alias` aus, um die systemweiten Pfad-Aliase aufzulisten. Eine
privilegierte Shell kann einen Alias definieren, ersetzen oder entfernen.

```
alias /play /dd/GAMES
dir /play
alias -d play
```

Namen unterscheiden nicht zwischen Groß- und Kleinschreibung und passen auf die
erste Komponente eines absoluten Pfades. Ein Ziel darf selbst mit einem anderen
Alias beginnen. IOMan weist Zyklen und Ketten mit mehr als acht Ersetzungen mit
Fehler 215 zurück. Fehlgeschlagene Änderungen lassen bestehende Zuordnungen
unverändert. Definitionen liegen im Speicher und werden beim Neustart zurückgesetzt.
Legen Sie wiederkehrende Definitionen im Root-Startskript ab.
