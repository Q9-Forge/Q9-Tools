# Qmfree

Q9 `mfree` command for displaying system memory allocation and free blocks.
The generated output file is `Qmfree`; the module header name is `mfree`.

The summary and extended map use the local `q9_gblkmp.a` wrapper around
`F$GBlkMp`. The wrapper copies fragment address/size pairs and returns the
minimum allocation size, fragment count, total RAM, and total free RAM.
