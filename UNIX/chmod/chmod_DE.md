# chmod

Ändert die Zugriffsrechte von Dateien und Verzeichnissen.

## Aufruf

```
chmod [-cfRv] Modus Datei ...
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-c` | Nur Dateien melden, deren Rechte geändert wurden |
| `-f` | Die meisten Fehlermeldungen unterdrücken |
| `-R` | Dateien und Verzeichnisse rekursiv ändern |
| `-v` | Für jede bearbeitete Datei eine Meldung ausgeben |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Setzt Rechte oktal (z. B. `755`) oder symbolisch als `[ugoa][+-=][rwxX],...`
(z. B. `u+x,go-w`), wobei `u` für Eigentümer, `o` für Öffentlich, `a` für beide
und `g` für Gruppe steht. Auf 68k hat Q9 keine eigenen Gruppenbits: dort gelten
die Eigentümerrechte für die ganze Gruppe, sodass `g` und die mittlere
Oktalziffer wirkungslos bleiben. Auf Zielen mit Gruppenbits ändert `g` diese.

## Beispiele

```
chmod 755 skript
chmod u+x,go-w meine_datei
chmod -R a+r /dd/USR/share
```
