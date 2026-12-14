# tr

Translate, delete, or squeeze characters in text streams.

## Usage

```text
tr [<opts>] <str1> [<str2>] [<path1>] [<path2>] [<opts>]
```

## Options

| Option | Description |
|--------|-------------|
| `-d` | Delete characters belonging to `<str1>` instead of translating. |
| `-c` | Use the complement of character set `<str1>`. |
| `-v` | Synonym for `-c`. |
| `-s` | Collapse adjacent repeated output characters that appear in `<str2>`. |
| `-z` | Read input file names from standard input, one per line. |
| `-z=<path>` | Read input file names from `<path>`, one per line. |
| `-?` | Display the command syntax and options. |

## Description

`tr` copies characters from `<path1>` (or standard input) to `<path2>` (or standard output), replacing each character found in `<str1>` with the character at the corresponding position in `<str2>`. If `<str2>` is shorter than `<str1>`, its last character is repeated for remaining positions.

With `-d`, matching characters are removed and `<str2>` is omitted. With `-c` or `-v`, matching is inverted to apply to characters not in `<str1>`.

## Examples

```text
tr abc ABC < input.txt
tr -d " \t" input.txt output.txt
tr -s " " "_" < spaced.txt
tr -c -d "0123456789\n" < data.txt
```
