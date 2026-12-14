# mv

Verschiebt Dateien oder benennt sie um, auch über Verzeichnis- und Gerätegrenzen hinweg.

## Aufruf

```
mv [<opts>] <old> <new>
mv -z[=<path>] <target-dir>
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-z` | Quelldateipfade zeilenweise von der Standardeingabe lesen und in `<target-dir>` verschieben. |
| `-z=<path>` | Quelldateipfade zeilenweise aus `<path>` lesen und in `<target-dir>` verschieben. |
| `-x` | Flag für das Ausführungsverzeichnis (aus Kompatibilitätsgründen akzeptiert; nicht implementiert). |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`mv` benennt `<old>` in `<new>` um oder verschiebt mit `-z` eine Liste von Quelldateien in das Verzeichnis `<target-dir>`. Zunächst wird ein atomares `rename()` versucht; schlägt dieses fehl (etwa über Gerätegrenzen hinweg), kopiert `mv` die Datei, vergleicht den vollständigen Bytestrom mit der Quelle und löscht die Quelle erst nach erfolgreicher Prüfung.

## Beispiele

```
mv oldname.txt newname.txt
mv report.txt /dd/ARCHIVE/report.txt
mv -z=files.txt /dd/BACKUP
```
