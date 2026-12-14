# banner

Print each string in large letters.

## Usage

```
banner [-c char] [-w width] string ...
```

## Options

| Option | Description |
| --- | --- |
| `-c char` | Draw letters using `char` (default `#`) |
| `-w width` | Output width in columns (default `80`); longer strings wrap |
| `-?` | Display help and exit |

## Description

Prints each argument as its own large banner using a built-in 5x7 pixel font
(7 lines high). Strings wider than the configured column width wrap onto
additional banner rows. If no string argument is given, `banner` exits with
status 2.

## Examples

```
banner HELLO
banner -c '*' -w 60 "Q9 OS"
```
