# alias

List, define, replace, or remove system-wide Q9 path aliases.

## Usage

```text
alias
alias <name> <absolute-path>
alias -d <name>
alias -?
```

## Options

| Option | Description |
| --- | --- |
| `-d <name>` | Remove the specified alias |
| `-?` | Show usage summary |

## Description

With no arguments, `alias` lists all active system-wide path aliases. A privileged shell can define or replace an alias by specifying `<name>` and `<absolute-path>`, or remove an alias with `-d <name>`.

Alias names are case-insensitive and match the first component of an absolute path. A target path may itself begin with another alias; IOMan rejects cycles and chains longer than eight substitutions with error 215. Failed updates leave existing mappings intact. Definitions reside in memory and are cleared on reboot.

## Examples

```text
alias
alias /play /dd/GAMES
dir /play
alias -d play
```
