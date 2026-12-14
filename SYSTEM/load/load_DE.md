# load

Lädt Moduldateien vom Datenträger in den Systemspeicher.

## Aufruf

```
load [<opts>] {<module> [<opts>]}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-s` | Geladene Module als sticky markieren, sodass sie bei null Verknüpfungen im Speicher bleiben. |
| `-l` | Pfad jeder geladenen Moduldatei ausgeben. |
| `-d` | Moduldateien aus dem Standard-Datenverzeichnis lesen. |
| `-d=<path>` | Moduldateien aus dem Verzeichnis `<path>` lesen. |
| `-c=<color>` | Bestimmte Speicherfarbe anfordern (`PATH`, `SYSRAM`, `VIDEO1`, `VIDEO2`; auf ARM64 nicht unterstützt). |
| `-i` | Nach einem Ladefehler mit den übrigen Dateien fortfahren. |
| `-z` | Moduldateinamen zeilenweise von der Standardeingabe lesen. |
| `-z=<file>` | Moduldateinamen zeilenweise aus `<file>` lesen. |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`load` lädt eine oder mehrere Q9-Moduldateien in den Systemspeicher (`F$Load`) und behält die geladenen Referenzen nach Programmende bei; mit `unlink` werden sie wieder freigegeben. Mit `-s` werden Module als sticky markiert und bleiben auch bei null Verknüpfungen resident, bis ein zusätzliches `unlink` oder eine Freigabe unter Speicherdruck erfolgt (die Quelldateien bleiben unverändert). Auf ARM64 nutzt `-d` das aktuelle Datenverzeichnis, und Speicherfarben (`-c=`) werden abgewiesen.

## Beispiele

```
load /dd/CMDS/dir
load -s -l mymod
load -d=/dd/CMDS -i -z=modules.txt
```
