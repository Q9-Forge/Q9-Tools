# Qpaths

Q9-Befehl `paths` für die Pfad- und Geräteinspektion. Für jeden angegebenen
Pfad werden Pfad-ID, Gerät, aktuelle Position und Dateigröße über die
Q9-GetStat-Aufrufe ausgegeben.

## ARM64, RV64, x86 and ESP32

Run `paths` to list system path numbers, device names, read/write access
and reference counts. A duplicate or inherited local path adds a reference
to the same system path. Use `pd 3` to inspect system path 3, for example.

`paths /dd/startup` opens the file for inspection and reports the command's
local path number, device, initial offset and file size. Use `-h` to print
numeric values in hexadecimal. An unavailable file size displays as zero.

The mode column uses `r` for read, `w` for write and `x` for execution.
For a live example on a windowed console, run `sleep 30 >/w2 &`, then
`paths`. Pass the number beside `/w2` to `pd` while the job is running.
The report should show local path 1 for `sleep`. Its path closes on exit.
