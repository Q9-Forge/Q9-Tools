# Q9-Tools UNIX

German version: [README_de.md](README_de.md)

UNIX style utilities for Q9 that have no counterpart of the same name among the Q9 commands,
each with the usual UNIX options. Like every Q9 tool they answer `-?` with a short
description and the list of options. The module of a tool carries the UNIX name (`ls`), the
module file the prefix `Q` (`Qls`), as in the other groups.

| Tool | Purpose |
|---|---|
| [banner](banner/README.md) | print each string in large letters |
| [calendar](calendar/README.md) | print the lines of the calendar file for today and tomorrow |
| [cat](cat/README.md) | concatenate files to standard output ('-' or no file: standard input) |
| [chmod](chmod/README.md) | change the permissions of files |
| [df](df/README.md) | report file system disk space usage (default: all attached RBF devices) |
| [du](du/README.md) | summarize disk usage of each file, recursively for directories |
| [ls](ls/README.md) | list directory contents (default: current directory) |
| [man](man/README.md) | display manual pages |
| [ps](ps/README.md) | report a snapshot of the current processes |
| [rm](rm/README.md) | remove files or directories |
| [tree](tree/README.md) | list directory contents as a tree (default: current directory) |
| [uniq](uniq/README.md) | filter adjacent matching lines ('-' or no input: standard input) |
| [uptime](uptime/README.md) | tell how long the system has been running |
| [version](version/README.md) | print system information (without options: all) |
| [wc](wc/README.md) | print line, word and byte counts ('-' or no file: standard input) |
| [whereis](whereis/README.md) | locate the binary, source and manual page files of commands |
| [who](who/README.md) | print information about users who are currently logged in |

## Common behaviour

- Options can be combined (`ls -la`); `--` ends the options where files follow.
- Exit status 0 on success, 1 on an error, 2 on a usage error.
- Error messages name the tool, the object and the Q9 error code (`error #000:216`).
- Text input with CR (Q9) or LF line ends is accepted; output lines end with CR.
- Mapping to Q9: permissions user = owner and other = public; on 68k the owner permissions
  cover the whole group (no group bits). Q9 keeps no load average and no login records:
  `uptime` shows the number of processes, `who` derives sessions from the login shells.

## Files

- `common/unix.h` – helpers shared by all tools (dates, user names, sizes, process access)
- `common/unix_svc.a` – system call wrappers for `ps`, `who`, `uptime`, `df`, `version`, `whereis`
- `manpages/*.1` – manual pages for `man`; install them in `/dd/SYS/MAN`

## Build and test

```sh
qmake -P AQQ all                     # in UNIX/ or in the Q9-Tools root
sh tools/tests/run_tool_tests.sh --target 68k --group UNIX
```

Status: [STATUS.md](STATUS.md). Only 68k for now; x86 and ARM64 are not built yet.
