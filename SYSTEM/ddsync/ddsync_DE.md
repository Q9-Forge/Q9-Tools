# ddsync

Zielseitiger serieller Dateisynchronisations-Empfänger für Q9-Systeme.

## Aufruf

```text
ddsync
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| *(keine)* | Läuft beim Start durch den Host-Sender direkt als serieller Protokollempfänger |

## Beschreibung

`ddsync` ist der Q9-seitige Empfänger zum Synchronisieren von System- und Programmdateien über eine vertrauenswürdige serielle Verbindung. Das Programm wird automatisch vom Host-Sender `ddsync.py` aus einer untätigen Q9-Shell gestartet.

Je nach Zielprofil meldet `ddsync` entweder `Q9SLOTS Q9SYNC1` (PC- und Pi-Profile) oder `Q9FIXED Q9SYNC1` (ESP32-Profil mit 120-Byte-Datenframes). Für jede Datei prüft `ddsync` Größe und CRC32 am Ziel, empfängt unkomprimierte oder LZ4-komprimierte Blöcke mit Frame-CRC32-Prüfung, verifiziert geschriebene Dateien durch Rücklesen und sichert Aktualisierungen über `.new`- und `.old`-Dateien.

Auf dem ESP32 aktualisiert der Host normalerweise nur `CMDS/`. Bei zwei Bootbänken meldet der Empfänger zusätzlich `Q9BANKS`. Mit `--boot` schreibt er auch `Q9Boot` in die inaktive Bank, prüft die Module und startet das System neu. Die bisherige Bootdatei bleibt als `Q9Boot.old` erhalten.

## Beispiele

```text
python3 tools/image/ddsync.py pc tools/image/x86/build/optiplex/dist --port /dev/cu.usbserial-12 --reboot
python3 tools/image/ddsync.py esp32 --port /dev/cu.usbserial-0001 --reboot
python3 tools/image/ddsync.py esp32 --port /dev/cu.usbserial-0001 --boot
python3 tools/image/ddsync.py pi400 kernel/ports/arm64/build/sdboot
```
