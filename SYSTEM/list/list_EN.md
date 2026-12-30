# list

Write the contents of one or more text files to standard output.

## Usage

```
list [<opts>] {<path> [<opts>]}
```

## Options

| Option | Description |
| --- | --- |
| `-z` | Read file names from standard input, one per line. |
| `-z=<path>` | Read file names from the file `<path>`, one per line. |
| `-x` | Accepted for command-line compatibility; paths are opened as given. |
| `-?` | Display the usage summary and exit. |

## Description

`list` opens each specified file and copies its contents to standard output. On a terminal, lines may end with CR, LF or CR LF; files and pipes get the bytes unchanged. Multiple file names may be passed directly on the command line or supplied through `-z`. Paths are opened as given without altering the working directory prefix.

## Examples

```
list /dd/startup
list file1.txt file2.txt
list -z=filelist.txt
```
