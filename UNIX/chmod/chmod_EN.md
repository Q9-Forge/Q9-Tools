# chmod

Change file access permissions.

## Usage

```
chmod [-cfRv] mode file ...
```

## Options

| Option | Description |
| --- | --- |
| `-c` | Report only files whose permissions actually change |
| `-f` | Suppress most error messages |
| `-R` | Change files and directories recursively |
| `-v` | Print a diagnostic for every file processed |
| `-?` | Display help and exit |

## Description

Sets permissions using an octal mode (such as `755`) or a symbolic clause list
`[ugoa][+-=][rwxX],...` (such as `u+x,go-w`), where `u` is owner, `o` is public,
`a` is both, and `g` is group. On 68k Q9 there are no separate group bits: owner
permissions apply to the whole group, so `g` and the middle octal digit have no
effect. On targets with group bits, `g` updates them.

## Examples

```
chmod 755 script
chmod u+x,go-w myfile
chmod -R a+r /dd/USR/share
```
