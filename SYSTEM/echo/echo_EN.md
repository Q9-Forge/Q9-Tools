# echo

Writes command-line text or lines from standard input or a file to standard output.

## Usage

```text
echo [<opts>] [<text>]
```

## Options

| Option | Description |
| --- | --- |
| `-n` | Write each word (or input line) on its own line |
| `-r` | Omit the trailing carriage return after the text |
| `-z` | Read text line by line from standard input |
| `-z=<file>` | Read text line by line from `<file>` |
| `-?` | Show usage help |

## Description

`echo` writes the non-option words from the command line to standard output separated by spaces, followed by a carriage return (`CR`). Options may appear anywhere on the command line.

When `-z` or `-z=<file>` is used, lines are read from standard input or `<file>` with trailing line endings stripped; each input line counts as one word, so `-n` and `-r` work identically to command-line words.

## Examples

```text
echo Hello world
echo -n one two three
echo -r Prompt:
echo -z=banner.txt
```
