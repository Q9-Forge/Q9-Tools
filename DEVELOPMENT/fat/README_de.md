# fat

Englische Fassung: [README.md](README.md)

Kommandozeilenwerkzeug für FAT32-Abbilder von SD-Karten: ein MBR mit einer FAT32-Partition, so wie die Raspberry-Pi-Firmware und der Q9-SD-Boot (Pi 400) sie lesen. Python 3 wird benötigt; weitere Pakete sind nicht erforderlich. Es ersetzt `mformat`/`mcopy` beim Bau der Pi-400-SD-Karte, ein Homebrew-Paket ist also nicht nötig.

Die Beispiele werden aus `Q9-Tools/DEVELOPMENT/fat` ausgeführt. Eine Übersicht bietet `./fat -?`, die Optionen eines Befehls etwa `./fat create -?`.

```sh
# SD-Karte für den Pi-400-Emulator mit dem Inhalt eines Verzeichnisses
./fat create sd.img --size 4G --label Q9PI400 --tree ./sd

./fat list sd.img
./fat extract sd.img ./output
python3 test_fat.py
```

`--size` nimmt Byte oder die binären Suffixe `K`, `M`, `G`. Das Abbild muss neu sein und wird als Sparse-Datei geschrieben. Partition 1 beginnt bei Sektor 2048 (1 MiB) und füllt das Abbild; die Clustergröße folgt der FAT32-Tabelle von Microsoft, und es werden mindestens 65525 Cluster (etwa 33 MiB) gebraucht.

Q9 nimmt nur SDHC/SDXC-Karten an. QEMU meldet eine Karte bis 2 GiB als SDSC und verlangt eine Zweierpotenz als Größe; der Pi-400-Emulator braucht also etwa `4G`. Bei anderen Größen gibt `create` einen Hinweis aus.

Namen, die gültige 8.3-Namen mit einheitlicher Schreibweise je Teil sind, werden Kurznamen (Kleinschreibung über die NT-Kennbits), alle anderen Langnamen mit einem Kurznamen `NAME~N`. Dateien und Verzeichnisse liegen zusammenhängend. Symbolische Links, Sonderdateien und Namen, die sich nur in der Schreibweise unterscheiden, werden abgewiesen. `test_fat.py` prüft einen Durchlauf `create`/`extract`, den Aufbau auf der Platte und, falls installiert, das Ergebnis mit mtools.

`qmake` in diesem Verzeichnis installiert `fat` wie `rbf` nach `DEVTOOLS/<host>/BIN` des SDK.
