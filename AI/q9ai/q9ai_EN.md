# q9ai

Talks to an AI that can also run commands on this computer if you allow it.

## Usage

```text
q9ai [-p] [-r rows] [-c columns] [-d port] [question]
```

## Options

| Option | Description |
| --- | --- |
| `-p` | Line by line instead of the split screen. |
| `-r rows` | Rows of the screen, 24 by default. |
| `-c columns` | Columns of the screen, 80 by default. |
| `-d port` | TCP port, 2099 by default (68k: device, `/x8` by default). |
| `question` | Asks a single question and ends. |
| `-?` | Displays the syntax. |

## Description

The AI does not run on Q9 but on another computer on the network. Start the program `q9ai_bridge.py` from Q9-Flux there; it connects to the waiting `q9ai`, which displays the command line to use.

The screen is split: the shell at the top, the conversation at the bottom. TAB switches between them, Ctrl-L redraws, Ctrl-C or `/quit` ends the program. `/help` lists further commands. A local window must understand ANSI sequences (`wansi`).

When the AI wants to run a command or read or write a file, `q9ai` asks first: `y` allows it once, `a` allows everything for the rest of the session, any other key refuses.

The connection is not encrypted, and the first computer that connects is accepted. `q9ai` displays its address. Use it only on your own network and choose `a` with care.

## Examples

```text
q9ai
q9ai -r 40 -c 120
q9ai Was macht der Befehl mdir
```

## See also

`wansi`, `ssh`
