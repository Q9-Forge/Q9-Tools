# Qdump

Gibt den Inhalt einer Datei, eines Geräts oder eines geladenen Moduls als
Hex-/ASCII-Dump (16 Byte pro Zeile) aus. Unterstützt Startoffset, `-c`, `-s`,
`-m`, `-x` und `-?`.

The ARM64 development port supports resident modules: `dump -m init`.
Use `-c` to print repeated rows, `-s` for a 256-byte sector offset, or a
starting byte offset such as `dump -m init 0x58`. The kernel copies bounded
chunks into process memory. File access now uses ARM64 IOMan and the read-only RFM backend, e.g.
`dump /dd/file 0x58`. `-x` opens relative names in the current execution directory.
