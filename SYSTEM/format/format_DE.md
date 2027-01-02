# format

Legt ein leeres RBF-Dateisystem auf einem Laufwerk an.

## Aufruf

```text
format <gerät> [<optionen>]
```

## Optionen

| Option | Beschreibung |
|--------|--------------|
| `-l=<name>` | Name des Laufwerks (Vorgabe `Q9`), druckbares ASCII, höchstens 32 (OS-9000: 31) Zeichen. |
| `-t=classic` | Klassisches OS-9-RBF mit 512-Byte-Sektoren (Vorgabe). |
| `-t=os9000` | OS-9000-RBF (Little Endian, 512-Byte-Blöcke). |
| `-c=<n>` | Sektoren je Cluster (nur klassisch). Vorgabe ist die kleinste Größe, bei der die Belegungstabelle passt. |
| `-r` | Bereit: ohne Rückfrage formatieren. |
| `-?` | Zeigt Aufrufsyntax und Optionen. |

## Beschreibung

`format` schreibt über den Rohpfad `<gerät>@` den Identifikationssektor, die Belegungstabelle und ein leeres Hauptverzeichnis. **Alle Daten auf dem Gerät gehen verloren.** Ohne `-r` zeigt `format` die Größe und fragt nach.

Klassische Laufwerke umfassen höchstens 16.777.215 Sektoren (8 GiB); eine größere Partition wird bis zu dieser Grenze formatiert. OS-9000-Laufwerke nutzen die ganze Partition.

Auf dem Pi 400 ist `/c0` die Partition 2 der SD-Karte. Ein mit `--rbf-size` gebautes Release-Image enthält sie unformatiert. Schreiben auf eine FAT-Partition wird abgewiesen.

## Beispiele

```text
format /c0
format /c0 -l=DATA -r
format /c0 -t=os9000 -r
dir /c0
```

## Siehe auch

`dir`, `makdir`, `copy`, `mbr`
