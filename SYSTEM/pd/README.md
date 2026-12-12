# Qpd

Q9-Befehl `pd` zur Anzeige des aktuellen Arbeits- oder Ausführungsverzeichnisses.
Liest die Standardpfad-Gerätenamen über `_gs_devn()` und unterstützt `-a`,
`-x`, `-d` und `-?`.

## Q9/ARM64

`pd` and `pd -d` show the data directory. `pd -x` shows the execution
directory, and `pd -a` shows both.

Run `paths`, then pass a decimal **system** path number to `pd`.
For example, `pd 1` reports the device, access mode, reference count and
each process sharing system path 1. The local path numbers beside each
PID belong to that process. SCF paths also show editing and echo options,
page length, column and line terminators. Path numbers can be reused after
close. Run `paths` again if the process has exited.
