# fat

Erzeugt, listet und extrahiert FAT32-Abbilder von SD-Karten.

## Aufruf

```text
fat create <image> --size <n> [--label <name>] [--tree <dir>]
fat list <image>
fat extract <image> <destination>
fat -?
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `--size <n>` | Größe des Abbilds in Byte oder mit binärem Suffix `K`, `M` oder `G` (`create`, Pflicht) |
| `--label <name>` | Datenträgername, höchstens 11 Zeichen (`create`, Vorgabe: `Q9`) |
| `--tree <dir>` | Füllt das Abbild mit den Dateien und Verzeichnissen aus `<dir>` (`create`) |
| `-?`, `-h`, `--help` | Kurzhilfe anzeigen |

## Beschreibung

`fat` schreibt ein SD-Karten-Abbild so, wie es die Raspberry-Pi-Firmware und der Q9-SD-Boot lesen: einen MBR mit einer FAT32-Partition (Typ `0x0C`) von Sektor 2048 bis zum Ende des Abbilds, zwei FATs, FSInfo und einen Ersatz-Bootsektor. Die Clustergröße folgt der FAT32-Tabelle von Microsoft; der Datenträger braucht mindestens 65525 Cluster (etwa 33 MiB). Nötig ist nur Python 3.

Bei `create` darf `<image>` noch nicht existieren; das Abbild wird als Sparse-Datei geschrieben. Namen, die gültige 8.3-Namen mit einheitlicher Schreibweise je Teil sind, werden als Kurznamen abgelegt (Kleinschreibung über die NT-Kennbits); alle anderen bekommen Langnamen-Einträge und einen Kurznamen `NAME~N`. Dateien und Verzeichnisse liegen zusammenhängend; symbolische Links, Sonderdateien und Namen, die sich nur in der Schreibweise unterscheiden, werden abgewiesen. Die Zeitstempel kommen von den Dateien des Hosts.

Q9 nimmt nur SDHC/SDXC-Karten an, und QEMU meldet eine Karte bis 2 GiB als SDSC; außerdem verlangt QEMU eine Zweierpotenz als Größe. Für den Pi-400-Emulator also etwa `4G` verwenden; bei anderen Größen gibt `create` einen Hinweis aus.

`list` und `extract` lesen Partition 1 eines Abbilds; `extract` legt ein neues Verzeichnis `<destination>` an.

## Beispiele

```text
fat create sd.img --size 4G --label Q9PI400 --tree ./sd
fat list sd.img
fat extract sd.img ./output
```
