# pwd

Print the current data or execution directory of the calling process.

## Usage

```
pwd [-x]
pwd -?
```

## Options

| Option | Description |
| --- | --- |
| `-x` | Print the current execution directory instead of the data directory. |
| `-?` | Display the usage summary and exit. |

## Description

`pwd` queries IOMan for the calling process's current working directory paths, which are inherited across `fork`. By default it prints the current data directory; with `-x` it prints the current execution directory. To change the shell's directories, use the shell builtins `chd` and `chx`.

## Examples

```
pwd
pwd -x
```
