# hostname

Displays or sets the system network host name.

## Usage

```text
hostname [<name>]
```

## Options

| Option | Description |
| --- | --- |
| `-?` | Show usage help |

## Description

When invoked without arguments, `hostname` queries the system host name (`gethostname`) and prints it to standard output. When given a single `<name>` argument, it sets the system host name (`sethostname`). Passing more than one argument returns an error.

On the 64-bit systems the name is kept in the file `/dd/SYS/hostname`; without it the name is `q9`.

## Examples

```text
hostname
hostname q9node1
```
