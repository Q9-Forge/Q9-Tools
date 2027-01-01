# code

Show the hexadecimal value of every byte a key sends.

## Usage

```text
code
```

## Options

| Option | Description |
|--------|-------------|
| `-?` | Display the command syntax. |

## Description

`code` switches standard input to raw single-byte reading: no echo, no pause, no end-of-file character, and the interrupt and quit characters are passed through. It prints one line per received byte: the character (control characters as `^X`, bytes from `80` upwards without a character) followed by its value in hexadecimal.

A key that sends an escape sequence, such as a cursor key, prints one line per byte. A key that sends nothing prints nothing. This makes `code` the tool to check keyboard layouts (`setkey`) and the bytes of special characters such as umlauts.

The interrupt or quit character of the terminal (usually `^C` or `^E`) ends `code`. The previous terminal options are then restored.

## Examples

```text
code
Press keys; ^C or ^E ends.
a  -> 61
^[ -> 1B
[  -> 5B
A  -> 41
```

The last three lines are the cursor-up key.
