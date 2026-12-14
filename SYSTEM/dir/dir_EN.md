# dir

Lists the contents of directories or metadata for regular files.

## Usage

```text
dir [<opts>] {<dir|file> [<opts>]}
```

## Options

| Option | Description |
| --- | --- |
| `-a` | Include entries starting with a dot |
| `-u` | Unformatted single-column output with full paths |
| `-s` | Preserve directory enumeration order without sorting |
| `-e` | Extended listing with owner, modification date, attributes, sector/ID, and size |
| `-d` | Append `/` to directory names |
| `-r` | Descend into subdirectories recursively |
| `-r=<num>` | Limit recursive descent to `<num>` levels |
| `-n` | Do not descend into directory operands during recursive listing (classic profile) |
| `-x` | Resolve relative paths or default directory in the execution directory |
| `-z` | Read directory paths from standard input (classic profile) |
| `-z=<path>` | Read directory paths from `<path>` (classic profile) |
| `-?` | Show usage help |

## Description

`dir` lists directory entries, defaulting to the current data directory (or the execution directory when `-x` is given). Multiple directory or regular file operands may be provided and are processed in order; on native targets, single-letter options may be combined (such as `-au` or `-de`).

When an operand names a regular file rather than a directory (supported on the native runtime port), `dir` prints the file name, or its owner, modification date, permissions (`dsewrewr`), and byte size when `-e` is specified.

Use `-r` to list subdirectories recursively, or `-r=<num>` to cap recursion at `<num>` levels (1–32 on the classic profile; a positive depth on native targets, defaulting to 32). On the classic profile, `-n -r` prints directory operands themselves without descending into them, and `-z` / `-z=<path>` reads directory paths from a list.

## Examples

```text
dir
dir -e /dd
dir -d -r=2 /dd/projects
dir -au /dd/src
dir -e /dd/README.md
```
