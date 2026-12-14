# deldir

Removes one or more directories from the Q9 system.

## Usage

```text
deldir [<opts>] {<dir> [<opts>]}
```

## Options

| Option | Description |
| --- | --- |
| `-z` | Read directory names from standard input |
| `-z=<file>` | Read directory names from `<file>` |
| `-x` | Resolve relative paths in the execution directory |
| `-e` | Accepted for compatibility; sector overwrite is unsupported |
| `-?` | Show usage help |

## Description

`deldir` deletes directories specified on the command line or read line by line via `-z` or `-z=<file>`. With `-x`, relative paths are resolved in the execution directory.

On native runtime targets (such as ARM64), `deldir` prompts with `Delete, List, or Quit (d, l, or q)` for each directory and recursively deletes its contents after confirmation. `-z=<file>` reads directory names from `<file>` and confirmations from standard input, whereas `-z` shares standard input for both. Device roots, directory symlinks, malformed or full 29-byte directory names, and paths deeper than 24 levels are refused; if an error occurs mid-traversal, earlier children may already be deleted while the current parent remains. On classic targets, `deldir` deletes only empty directories by clearing the directory attribute and unlinking them.

## Examples

```text
deldir old_work
deldir -x tmp_bin
deldir -z=dirs.lst
```
