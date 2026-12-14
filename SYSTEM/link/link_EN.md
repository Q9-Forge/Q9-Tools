# link

Increment the link count of resident modules already in memory.

## Usage

```
link [<opts>] {<modname> [<opts>]}
```

## Options

| Option | Description |
| --- | --- |
| `-z` | Read module names from standard input, one per line. |
| `-z=<path>` | Read module names from the file `<path>`, one per line. |
| `-?` | Display the usage summary and exit. |

## Description

`link` searches only modules that are already resident in memory and increments their link count (`F$Link`). Each successful link remains active after `link` exits; use `unlink` to release the reference. Multiple module names can be given on the command line or supplied via `-z`.

## Examples

```
link shell
link -z=modules.txt
```
