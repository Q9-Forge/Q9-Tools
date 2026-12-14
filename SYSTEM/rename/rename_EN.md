# rename

Rename a file or directory.

## Usage

```text
rename [<opts>] <path> <name> [<opts>]
```

## Options

| Option | Description |
|--------|-------------|
| `-x` | Accepted for compatibility (execution directory flag; no effect on rename). |
| `-?` | Display the command syntax and options. |

## Description

`rename` changes the name of the file or directory specified by `<path>` to `<name>`. Exactly two path arguments (the old path and the new name) must be provided.

## Examples

```text
rename oldname.txt newname.txt
rename /dd/tmp/draft /dd/tmp/final
```
