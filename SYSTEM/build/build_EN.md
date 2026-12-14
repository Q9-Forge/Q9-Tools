# build

Create a text file from standard input.

## Usage

```text
build <path>
build -?
```

## Options

| Option | Description |
| --- | --- |
| `-?` | Show usage summary |

## Description

`build` creates or overwrites `<path>` and copies lines from standard input into the file until end-of-file (EOF). It is useful for creating short configuration files or scripts directly from the shell or via input redirection.

## Examples

```text
build startup
build notes.txt < template.txt
```
