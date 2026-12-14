# load

Load module files from disk into system memory.

## Usage

```
load [<opts>] {<module> [<opts>]}
```

## Options

| Option | Description |
| --- | --- |
| `-s` | Mark each loaded module as sticky so it stays in memory at zero links. |
| `-l` | Print the path of each loaded module file. |
| `-d` | Read module files from the default data directory. |
| `-d=<path>` | Read module files from the directory `<path>`. |
| `-c=<color>` | Request a specific memory color (`PATH`, `SYSRAM`, `VIDEO1`, `VIDEO2`; not supported on ARM64). |
| `-i` | Continue loading remaining files after an error. |
| `-z` | Read module file names from standard input, one per line. |
| `-z=<file>` | Read module file names from `<file>`, one per line. |
| `-?` | Display the usage summary and exit. |

## Description

`load` loads one or more Q9 module files into system memory (`F$Load`) and retains the loaded references after the command exits; use `unlink` to release them. With `-s`, modules are marked sticky and remain resident at zero links until an extra `unlink` or memory pressure reclaim occurs (without modifying the source files). On ARM64, `-d` uses the current data directory and memory colors (`-c=`) are rejected.

## Examples

```
load /dd/CMDS/dir
load -s -l mymod
load -d=/dd/CMDS -i -z=modules.txt
```
