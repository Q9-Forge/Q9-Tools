# Qchmod

German version: [README_de.md](README_de.md)

`Qchmod` is the UNIX `chmod` for Q9, part of the group [UNIX](../README.md). The module is
named `chmod`, the module file `Qchmod`.

Change the permissions of files.

## Usage

```
Usage:    chmod [-cfRv] mode file ...
Purpose:  change the permissions of files
     -c   like verbose but report only when a change is made
     -f   suppress most error messages
     -R   change files and directories recursively
     -v   output a diagnostic for every file processed
mode:     octal (e.g. 755) or [ugoa][+-=][rwxX],... (e.g. u+x,go-w)
          u = owner, o = public, a = both; g = group bits where the target
          has them (otherwise the owner permissions cover the group)
```

## Notes

Mode: octal (e.g. `755`) or `[ugoa][+-=][rwxX],...` (e.g. `u+x,go-w`). `u` = owner, `o` =
public, `a` = both. On 68k Q9 has no group permissions: the owner permissions apply to the
whole group, so `g` and the middle octal digit have no effect. On targets with group bits (x86)
`g` changes those.

## Build

Built with `qmake -P AQQ` from the Q9-Tools root or from this directory; the module
goes to `$(TARGET_OUTPUT_DIR)` of the profile (68k).
