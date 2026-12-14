# Qdump

Gibt den Inhalt einer Datei, eines Geräts oder eines geladenen Moduls als
Hex-/ASCII-Dump (16 Byte pro Zeile) aus. Unterstützt Startoffset, `-c`, `-s`,
`-m`, `-x` und `-?`.

Die ARM64-Entwicklungsportierung unterstützt residente Module: `dump -m init`.
Verwende `-c`, um wiederholte Zeilen auszugeben, `-s` für einen
256-Byte-Sektor-Offset oder einen Start-Byte-Offset wie `dump -m init 0x58`.
Der Kernel kopiert begrenzte Blöcke in den Prozessspeicher. Der Dateizugriff
nutzt nun ARM64-IOMan und das schreibgeschützte RFM-Backend, z. B.
`dump /dd/file 0x58`. `-x` öffnet relative Namen im aktuellen
Ausführungsverzeichnis.
