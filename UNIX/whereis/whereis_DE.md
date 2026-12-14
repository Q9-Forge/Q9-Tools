# whereis

Findet Programm-, Handbuch- und Quelldateien zu Befehlen.

## Aufruf

```
whereis [-bms] [-B Verz... -f] [-M Verz... -f] [-S Verz... -f] Name ...
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-b` | Nur nach Programmen suchen |
| `-m` | Nur nach Handbuchseiten suchen |
| `-s` | Nur nach Quelldateien suchen |
| `-B Verz...` | Eigene Programmverzeichnisse (statt `PATH`, `/dd/CMDS`) |
| `-M Verz...` | Eigene Handbuchverzeichnisse (statt `MANPATH`, `/dd/SYS/MAN`) |
| `-S Verz...` | Eigene Quellverzeichnisse (statt `/dd/SRC`) |
| `-f` | Verzeichnisliste vor den Befehlsnamen abschließen |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Durchsucht Standard- oder angegebene Verzeichnisse nach ausführbaren Modulen,
Handbuchseiten und Quelldateien für jeden `Name`. Ein im Speicher geladenes
Modul wird als `<Name> (module)` ausgegeben. Nach `-B`, `-M` oder `-S` beendet
`-f` die Verzeichnisliste vor den Befehlsnamen.

## Beispiele

```
whereis ls
whereis -bm cat more
whereis -B /dd/CMDS /dd/USR/CMDS -f tree
```
