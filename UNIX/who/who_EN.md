# who

Show who is currently logged in.

## Usage

```
who [-bHmqsu] [am i]
```

## Options

| Option | Description |
| --- | --- |
| `-b` | Print time of last system boot |
| `-H` | Print column headings above the output |
| `-m` | Show only the caller's own terminal (same as `am i`) |
| `-q` | Print all login names and total user count |
| `-s` | Print only name, line, and login time (default) |
| `-u` | Include the process ID of each login shell |
| `-?` | Display help and exit |

## Description

Reports active user sessions. Because Q9 keeps no login records, a session is
identified as a shell running on a terminal whose parent process is not a shell
on the same terminal; that shell's start time is reported as the login time.

## Examples

```
who
who -Hu
who am i
who -b
```
