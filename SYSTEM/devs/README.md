# Qdevs

Displays the system device table of the Q9-System.
The delivered file is `Qdevs`; the module header is `devs`.

The current implementation safely reads the device-table dimensions through
`_getsys()`. The individual entries reside in kernel memory; a full name
listing uses the Q9 kernel memory-copy service `F$CpyMem`.
