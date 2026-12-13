# Qmore

`more` displays files or piped output one screen at a time.

## Usage

```
more [-n lines] [file ...]
```

- `-n N`: screen height in lines (default 23 or `$LINES - 1`)
- `-?`: display help

## Keys

- `Space`: next page
- `Enter`: next line
- `d`: half page
- `q`: quit

## Examples

```
more /dd/SYS/MAN/dir
man dir | more
md /dd/SYS/MAN/dir | more
```
