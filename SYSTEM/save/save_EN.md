# save

Write resident modules from memory to disk files.

## Usage

```text
save [<opts>] {<modname>}
```

## Options

| Option | Description |
|--------|-------------|
| `-f=<path>` | Output file path for the next module (defaults to the module name). |
| `-r` | Overwrite existing output files. |
| `-x` | Create output files in the execution directory. |
| `-z` | Read module names from standard input, one per line. |
| `-z=<path>` | Read module names from `<path>`, one per line. |
| `-?` | Display the command syntax and options. |

## Description

`save` locates each named module currently resident in memory and writes its complete module image to a file. By default, output is written to a file matching the module name in the current data directory, and existing files are not overwritten unless `-r` is given.

## Examples

```text
save shell
save -r -f=/dd/tmp/shell.mod shell
save -x -r mymod
```
