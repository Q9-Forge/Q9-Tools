# rbf

Erzeugt, listet, extrahiert und prüft rohe RBF-Dateisystemabbilder.

## Aufruf

```text
rbf create <image> --size <n> --format <fmt> [--sector-size <bytes>] [--label <name>] [--tree <dir>] [--place <path=lsn>]...
rbf list <image> [--sector-size <bytes>] [--offset <bytes>]
rbf extract <image> <destination> [--sector-size <bytes>] [--offset <bytes>]
rbf check <image> [--fix] [--sector-size <bytes>] [--offset <bytes>]
rbf -?
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `--size <n>` | Abbildgröße in Bytes oder mit Binärsuffix `K`, `M` bzw. `G` (`create`, erforderlich) |
| `--format <fmt>` | Dateisystemformat: `os9-68k` oder `os9000-x86` (`create`, erforderlich) |
| `--sector-size <bytes>` | Sektorgröße: `256`, `512`, `1024`, `2048` oder `4096` (Standard: `256` für `os9-68k`, `512` für `os9000-x86`) |
| `--label <name>` | Datenträgername (`create`, Standard: `RBF`) |
| `--tree <dir>` | Abbild mit Dateien und Verzeichnissen aus `<dir>` befüllen (`create`) |
| `--place <path=lsn>` | Datei `<path>` aus `--tree` zusammenhängend ab Sektor `<lsn>` ablegen (`create`, nur `os9-68k`, wiederholbar) |
| `--offset <bytes>` | Byte-Offset des Dateisystems in einer Containerdatei (`list`, `extract`, `check`, Standard: `0`) |
| `--fix` | Verlorene Bitmap-Blöcke freigeben, wenn sonst keine Konsistenzfehler vorliegen (`check`) |
| `-?`, `-h`, `--help` | Aufrufhilfe anzeigen |

## Beschreibung

`rbf` bearbeitet rohe OS-9/68k- und Little-Endian-OS-9000/x86-RBF-Dateisystemabbilder. Es benötigt Python 3 und erzeugt weder Bootsektoren noch Partitionstabellen.

Bei `create` darf `<image>` noch nicht existieren. Importierte Namen müssen ASCII sein und dürfen höchstens 28 Zeichen (`os9-68k`) bzw. 43 Zeichen (`os9000-x86`) umfassen; symbolische Links und Sonderdateien werden abgewiesen, Inhalte werden byteweise ohne Wirtsrechte, Besitz oder Zeitstempel kopiert. `--place` reserviert zusammenhängende Sektoren für eine Datei, bevor der übrige Verzeichnisbaum geschrieben wird.

Beim Lesen überschreibt `--sector-size` den Wert aus dem Identifikationssektor (ältere 68k-Abbilder ohne Angabe nutzen 256 Bytes). `extract` legt ein neues Zielverzeichnis `<destination>` an; RBF-Hardlinks und Verzeichniszyklen werden abgewiesen. `check` prüft Deskriptoren, Segmente, Bitmap-Konsistenz, `.`/`..`-Einträge, Dateigrößen und OS-9000-Linkzähler und liefert bei Konsistenz den Rückgabewert `0`.

## Beispiele

```text
rbf create disk68.img --format os9-68k --size 10M --label DATEN
rbf create diskx86.img --format os9000-x86 --size 10M --tree ./dateien
rbf create flash.img --format os9-68k --sector-size 512 --size 8064K --tree ./dd --place Q9Boot=128
rbf list diskx86.img
rbf extract diskx86.img ./ausgabe
rbf check diskx86.img --fix
```
