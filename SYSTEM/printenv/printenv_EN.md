# printenv

Print the environment variables of the current process.

## Usage

```
printenv [<opt>]
```

## Options

| Option | Description |
| --- | --- |
| `-?` | Display the usage summary and exit. |

## Description

`printenv` writes each environment string from the current process environment to standard output, one per line. Any argument other than `-?` is rejected as an unrecognized option.

## Examples

```
printenv
printenv -?
```
