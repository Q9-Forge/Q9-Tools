# Q9-Tools – Status

German version: [STATUS_de.md](STATUS_de.md)

As of 2026-12-03. Built with profile `AQQ` against the C library of Q9-QCC `main` (fe519a0), checked
in the Q9-Flux emulator (68030) on the standard image.

## Traffic light

| Mark | Meaning |
|---|---|
| 🟢 | builds, starts, a typical call gives the expected result |
| 🟡 | builds and starts, but limited: function incomplete, output wrong, or only the start checked (peer or device missing) |
| 🔴 | does not build, or the core function fails |
| ⚪ | no Q9 target (host-only tool), not checked here |

## Summary

| Group | 🟢 | 🟡 | 🔴 | ⚪ | Total |
|---|---:|---:|---:|---:|---:|
| SYSTEM | 34 | 7 | 7 | 0 | 48 |
| NETWORK | 5 | 8 | 16 | 0 | 29 |
| MEDIA | 0 | 4 | 0 | 0 | 4 |
| DEVELOPMENT | 1 | 0 | 0 | 2 | 3 |
| **Total** | **40** | **19** | **23** | **2** | **84** |

66 of 82 Q9 tools build. All 66 start in the emulator without a crash.

## Common causes

1. **`stdin`, `stdout` and `stderr` are only placeholders on 68k.** In
   `Q9-QCC/Q9-DEFS/include/stdio.h` they are declared for 68k as `static FILE *stdout;` and so on, that
   is null pointers. Consequences:
   - Text written with `fputs`/`fprintf(stdout, …)` does show up on the terminal, but it ignores
     redirection and pipes (`Qecho abc >file` puts the words on the screen).
   - `fwrite`/`fread` on `stdout`/`stdin` transfer nothing: `list` and `tee` print nothing.
   - Output with `printf` is not affected (`date >file` and `printenv >file` work).

   Nearly every tool is affected at least in its help text. The fix belongs in Q9-QCC: the three
   streams have to point into the library's stream table `_iob`.
2. **Network configuration database (phase D) deferred:** routes, interfaces, inetd and host.conf are
   missing from the library. It is still open whether the configuration will be file-based under
   `/etc` in future.
3. **RPC client (phase E) missing:** `clnt_*` and `pmap_*` are not in the library yet.
4. **Kernel structures:** `mdir`, `devs` and `procs` need a copy from kernel memory (`Q$CpyMem`) for
   names and complete fields.

The linker reports only the first missing symbol, so a tool that does not build may lack more.

## SYSTEM

| Tool | Light | Cause / note |
|---|---|---|
| attr | 🟢 | |
| binex | 🟢 | S-records checked |
| break | 🟡 | only the start checked (calls the system debugger) |
| chown | 🟢 | |
| cmp | 🟢 | |
| copy | 🟢 | |
| count | 🟢 | |
| date | 🟢 | |
| dcheck | 🟡 | read-only, no repair; works with `/dd@`, error 214 with `/dd` |
| deiniz | 🟢 | |
| del | 🟢 | `-z` reads from `stdin` (cause 1) |
| deldir | 🔴 | an empty directory just created: "unable to remove directory" – error 214 |
| devs | 🟡 | no driver or descriptor names (cause 4) |
| dir | 🟢 | `dir`, `dir -e` |
| dump | 🟢 | |
| echo | 🔴 | the words do not go into a redirection or pipe (cause 1) |
| events | 🔴 | not implemented: "requires the Q9 event-table query service" |
| fixmod | 🟢 | `-u` checked |
| free | 🔴 | error 208: the file manager does not know status code $43 (free space) |
| grep | 🟢 | |
| help | 🟡 | not checked with a help file; writes through `stdout` (cause 1) |
| hostname | 🔴 | does not build: `sethostname` missing (would have to write into the data module `inetdb`, or later to `/etc`) |
| ident | 🟢 | its format text still prints a foreign system name (naming rule) |
| iniz | 🟢 | |
| link | 🟢 | |
| list | 🔴 | prints nothing (`fwrite` to `stdout`, cause 1) |
| load | 🟢 | |
| makdir | 🟢 | |
| mbr | 🟡 | finds no format on `/dd@` although it is RBF; texts still in German instead of English |
| mdir | 🟡 | no module names, wrong sizes (cause 4) |
| mfree | 🟢 | |
| mv | 🟢 | |
| paths | 🟢 | |
| pd | 🟢 | |
| pr | 🟢 | |
| printenv | 🟢 | |
| procs | 🟡 | columns shifted (priority/age), no module names (cause 4) |
| qid | 🟢 | |
| qsort | 🟢 | |
| rename | 🟢 | |
| save | 🟢 | the saved module equals the file |
| setime | 🟢 | |
| sleep | 🟢 | |
| tee | 🔴 | writes nothing (`fread`/`fwrite` on `stdin`/`stdout`, cause 1) |
| touch | 🟢 | |
| tr | 🟢 | |
| unlink | 🟢 | |
| what | 🟢 | |

## NETWORK

| Tool | Light | Cause / note |
|---|---|---|
| beam | 🟡 | sends, but reports 2 packets sent for a count of 1 |
| bootptest | 🟡 | only the start checked (no BOOTP server) |
| bootpwait | 🟡 | only the start checked (no BOOTP server) |
| host | 🟢 | `localhost` → 127.0.0.1 |
| hostconf | 🔴 | does not build: `endhostconfent` (cause 2) |
| ifconfig | 🔴 | "can't read address for en0" – the interface query fails, cause open |
| inetd | 🔴 | does not build: `getinetdent` (cause 2) |
| intent | 🔴 | does not build: `endintent` (cause 2) |
| mrecv | 🟡 | only the start checked; prints received data with `fwrite(stdout)` (cause 1) |
| msend | 🟡 | sends without an error, reception not checked |
| netstat | 🔴 | does not build: `endroutent` (cause 2) |
| ping | 🟡 | the reply arrives, but the sender is shown as 0.0.0.0 instead of 127.0.0.1 |
| proto | 🟢 | `tcp` → 6 |
| rdir | 🔴 | does not build: `clnt_call` (cause 3) |
| rmsg | 🔴 | does not build: `clnt_call` (cause 3) |
| route | 🔴 | does not build: `endroutent` (cause 2) |
| routectl | 🔴 | does not build: `delroutent` (cause 2) |
| rpcinfo | 🔴 | does not build: `clnt_call` (cause 3) |
| rpcmap | 🔴 | does not build: `pmap_getmaps` (cause 3) |
| rpcnull | 🔴 | does not build: `clnt_call` (cause 3) |
| rpcport | 🔴 | does not build: `pmap_getport` (cause 3) |
| rpcscan | 🔴 | does not build: `pmap_getport` (cause 3) |
| rpcudp | 🔴 | does not build: `clnt_call` (cause 3) |
| rsort | 🔴 | does not build: `clnt_call` (cause 3) |
| service | 🟢 | `telnet tcp` → 23 |
| tcprecv | 🟢 | file transfer over loopback, file identical |
| tcpsend | 🟢 | file transfer over loopback, file identical |
| telnet | 🟡 | no error message without a server (status 0); keyboard input through `stdin` (cause 1) |
| tftp | 🟡 | only the start checked (no TFTP server) |

## MEDIA

| Tool | Light | Cause / note |
|---|---|---|
| mixer | 🟡 | the standard image has no device `/mix` (error 221); does not know `-?` |
| modplay | 🟡 | does not know `-?` (taken as a file name); playback only with the sound image (Q9-Flux tests) |
| mp3play | 🟡 | as modplay |
| opmplay | 🟡 | as modplay |

## DEVELOPMENT

| Tool | Light | Cause / note |
|---|---|---|
| iso2kr | ⚪ | host tool without a Q9 profile |
| kr2iso | ⚪ | host tool without a Q9 profile |
| xiz | 🟢 | unpacking on Q9 byte-identical to the host (2026-12-02) |

## How it was checked

1. **Build:** each tool directory on its own with `qmake -P AQQ all`. For this the new `qclib.l` and
   `q9_start.r` were staged into `Q9SDK/Q9/68K/LIBS` for the run and put back afterwards.
2. **Start:** all built tools were copied into a copy of the image and started once with `-?`.
3. **Function:** one typical, harmless call per tool, for example `dir -e`, `grep hello t1`,
   `fixmod -u`, `save` with a compare, `tcpsend`/`tcprecv` over loopback or `host localhost`. A tool
   that needs a peer (BOOTP, TFTP, Telnet) or a device is checked only for its start (🟡).
