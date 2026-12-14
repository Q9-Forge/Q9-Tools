# ddsync

Führen Sie den Sender aus dem Repository `Q9-OS` mit einer untätigen Q9-Shell
über eine vertrauenswürdige serielle Verbindung aus. Der Sender startet den Empfänger.

```sh
python3 tools/image/ddsync.py pc tools/image/x86/build/optiplex/dist --port /dev/cu.usbserial-12 --reboot
python3 tools/image/ddsync.py esp32 --port /dev/cu.usbserial-0001 --reboot
python3 tools/image/ddsync.py pi400 kernel/ports/arm64/build/sdboot
```

Verwenden Sie `--bootstrap` einmalig auf einem Pi, auf dem noch `usbinstall` v4
läuft. Der Host nutzt dieses Protokoll nur zur Installation von `CMDS/ddsync`.
Der Pi startet den SD-Bootstrap nach einer Änderung normalerweise über den
RAM-Updater. Verwenden Sie `--no-boot`, um in der Shell zu bleiben. Der
PC-Recovery-Installer arbeitet unabhängig, bevor Q9 bootet.

## Protokoll

Der PC- und Pi-Empfänger meldet `Q9SLOTS Q9SYNC1`. Jeder Frame endet mit der
Little-Endian-CRC32 seiner Nutzdaten. Der Empfänger fordert mit `H` einen
108-Byte-Header an. Der Header enthält drei 32-Bit-Little-Endian-Felder für
die unkomprimierte Größe, die unkomprimierte CRC32 und die übertragene Größe,
gefolgt von einem mit NUL aufgefüllten relativen ASCII-Pfad von 96 Bytes. Eine
kleinere übertragene Größe kennzeichnet einen einzelnen rohen LZ4-Block.

* `B` fordert bis zu 4096 Bytes der übertragenen Daten an. `R` fordert den
  letzten Frame erneut an. Der Empfänger prüft sowohl die Frame- als auch die
  Datei-CRC.
* `S` bedeutet, dass das Ziel bereits übereinstimmt. `W` bedeutet, dass eine
  geschlossene Datei die Rückleseprüfung und Veröffentlichung bestanden hat. `E`
  beendet die Sitzung.
* Ein vollständig aus Nullen bestehender Header beendet die Dateiliste. Der
  Empfänger antwortet mit `K`.

Das Recovery-Profil verwendet rohe Frames und kann identische Dateien aus `/r0`
wiederverwenden. Es bereitet die Bootdatei vor und schreibt reguläre Dateien
direkt nach `/h0`. Das Wechselmedien-Profil verwendet druckbare Hex-Zeilen mit
bis zu 120 Bytes, die jeweils mit `A` bestätigt werden. Es bereitet jede Datei
unter `/dd` vor und fordert nach dem Rücklesen `COMMIT` mit `V` an. Der Host
beendet die Sitzung mit `DONE` oder `BOOT`, wartet auf `K` und sendet `GO` vor
dem RAM-Boot.

Die PC- und Pi-Profile reservieren `q9boot.new` für die Bereitstellung und
`q9boot.old` für die Wiederherstellung. Eine fehlgeschlagene Übertragung kann
frühere Dateien installiert lassen. Wiederholen Sie die Übertragung vor einem
Neustart.

## Bootbänke auf dem ESP32

Der ESP32 verwendet denselben rohen SCF-Transport wie der PC. Sein Handshake
`Q9FIXED Q9SYNC1` wählt 120-Byte-Datenblöcke, sodass ein Frame in das gepollte
UART-FIFO passt. Jeder Befehl ist auf 24 KiB begrenzt.

Auf dem ESP32 aktualisiert der Host normalerweise nur `CMDS/`. Bei zwei Bootbänken meldet der Empfänger zusätzlich `Q9BANKS`. Mit `--boot` schreibt er auch `Q9Boot` in die inaktive Bank, prüft die Module und startet das System neu. Die bisherige Bootdatei bleibt als `Q9Boot.old` erhalten.

Der Empfänger überprüft `.new`, bevor er den vorherigen Befehl in `.old`
umbenennt. Nach der Veröffentlichung entfernt er diese Sicherung. Eine bereits
vorhandene Bereitstellungs- oder Sicherungsdatei verhindert das Ersetzen, damit
ein erneuter Versuch keine Wiederherstellungsdaten zerstört.
