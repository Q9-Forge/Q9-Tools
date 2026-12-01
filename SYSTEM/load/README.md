# Qload

Q9 `load` command for loading modules into memory (`F$Load`).
The generated output file is `Qload`; the module header name is `load`.

The ARM64 build uses this same source and installs an executable `load` module
in `/dd/CMDS`. On that port, `-d` means the current data directory; `-d=path`
selects an explicit prefix. `-l`, `-i`, `-z`, `-z=file`, multiple filenames and
shell quoting are supported. `-s` requests sticky residency; modules remain at
zero links until an extra unlink or idle-group pressure reclaim. The effective
sticky attribute is directory metadata; source module files remain unchanged.
Memory colors are rejected.
The ARM64 adapter retains loaded modules after the utility exits; `unlink`
releases those resident references. `load` itself runs as an ordinary command.
