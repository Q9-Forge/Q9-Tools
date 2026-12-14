# touch

Update file modification timestamps to the current time or create empty files.

## Usage

```text
touch [<opts>] {<path> [<opts>]}
```

## Options

| Option | Description |
|--------|-------------|
| `-c` | Do not create files that do not already exist. |
| `-q` | Continue processing remaining paths after an error. |
| `-?` | Display the command syntax and options. |

## Description

`touch` opens each specified `<path>` and updates its modification timestamp in the file descriptor to the current system time via `_os_gs_fd()` and `_os_ss_fd()`.

If a file does not exist, `touch` creates it with owner read/write permissions unless `-c` is given. Without `-q`, processing stops on the first error.

## Examples

```text
touch notes.txt
touch -c existing.dat
touch -q file1.txt file2.txt
```
