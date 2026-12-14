# copy

Copy files, optionally verifying the written data.

## Usage

```text
copy [<opts>] <srcpath> <dstpath>
copy [<opts>] -z[=<path>] <dir>
```

## Options

| Option | Description |
| --- | --- |
| `-v` | Read back and verify copied files byte by byte |
| `-p` | Quiet mode; suppress printing destination file names |
| `-a` | Stop on the first copy error when processing a `-z` list |
| `-r` | Overwrite existing destination file (accepted for compatibility) |
| `-n` | Create a new destination file (accepted for compatibility) |
| `-b[=]<n>` | Copy buffer size in KB (`1`–`64`, default: `4`) |
| `-z=<path>` | Read source file paths from `<path>` and copy into `<dir>` |
| `-z` | Read source file paths from standard input and copy into `<dir>` |
| `-?` | Show usage summary |

## Description

`copy` copies `<srcpath>` to `<dstpath>`, or copies each file listed via `-z` into the destination directory `<dir>` using the source file's base name.

When `-v` is specified, the written destination file is read back and compared byte by byte against the source file. Unless `-p` is given, each destination path is printed to standard output after copying.

## Examples

```text
copy startup startup.bak
copy -v -b=16 kernel.bin /h0/Q9Boot
copy -v -a -z=files.lst /dd/CMDS
```
