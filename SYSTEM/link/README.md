# Qlink

Q9 `link` command for linking resident modules in memory (`F$Link`).
The generated output file is `Qlink`; the module header name is `link`.

On ARM64 this same source builds `/dd/CMDS/link`. It searches resident modules
only and retains each successful link after utility exit; `unlink` releases
it. Multiple names, `-?`, `-z` and `-z=file` are supported.
