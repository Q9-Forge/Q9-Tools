# Q9-Tools NETWORK – status

German version: [STATUS_de.md](STATUS_de.md)

Overview: [../STATUS.md](../STATUS.md)

As of 2026-12-03. 68k: built with profile `AQQ` against the C library of Q9-QCC `main` (a682602) with the fix of Q9-QCC PR #43, checked in the Q9-Flux emulator (68030).

## Legend

| Mark | Meaning |
|---|---|
| 🟢 | builds, starts, a typical call gives the expected result |
| 🟡 | builds and starts, but limited (function incomplete, output wrong, or only the start checked) |
| 🔴 | does not build, or the core function fails |
| ⚪ | no Q9 target (host-only tool) |
| ✗ | not available yet for this architecture (planned) |
| — | not possible on this architecture for system reasons |

No Q9/x86 tool is available yet: the SDK has no x86 headers and no x86 C library; so far only test builds of the objects exist (docs/X86_PORTING_STATUS.md).

The causes 1 to 6 named in the notes are explained in [../STATUS.md](../STATUS.md#common-causes).

## Tools

| Tool | 68k | x86 | ARM64 | Cause / note |
|---|:-:|:-:|:-:|---|
| beam | 🟡 | ✗ | ✗ | sends count + 1 packets as intended (start packet 0 to end packet); reception not checked |
| bootptest | 🟡 | ✗ | ✗ | only the start checked (no BOOTP server) |
| bootpwait | 🟡 | ✗ | ✗ | only the start checked (no BOOTP server) |
| host | 🟢 | ✗ | ✗ | `localhost` → 127.0.0.1 |
| hostconf | 🔴 | ✗ | ✗ | does not build: `endhostconfent` (cause 2) |
| ifconfig | 🟢 | ✗ | ✗ | enet0 (default) and lo0 checked; needs Q9-QCC PR #44 (struct field by value), before it printed 0.0.0.0 or crashed |
| inetd | 🔴 | ✗ | ✗ | does not build: `getinetdent` (cause 2) |
| intent | 🔴 | ✗ | ✗ | does not build: `endintent` (cause 2) |
| mrecv | 🟢 | ✗ | ✗ | receives the message of msend over multicast (needs cause 1 fixed) |
| msend | 🟢 | ✗ | ✗ | message received by mrecv |
| netstat | 🔴 | ✗ | ✗ | does not build: `endroutent` (cause 2) |
| ping | 🟢 | ✗ | ✗ | reply from 127.0.0.1; needs Q9-QCC PR #44 (struct field by value), before it showed 0.0.0.0 |
| proto | 🟢 | ✗ | ✗ | `tcp` → 6 |
| rdir | 🔴 | ✗ | ✗ | does not build: `clnt_call` (cause 3) |
| rmsg | 🔴 | ✗ | ✗ | does not build: `clnt_call` (cause 3) |
| route | 🔴 | ✗ | ✗ | does not build: `endroutent` (cause 2) |
| routectl | 🔴 | ✗ | ✗ | does not build: `delroutent` (cause 2) |
| rpcinfo | 🔴 | ✗ | ✗ | does not build: `clnt_call` (cause 3) |
| rpcmap | 🔴 | ✗ | ✗ | does not build: `pmap_getmaps` (cause 3) |
| rpcnull | 🔴 | ✗ | ✗ | does not build: `clnt_call` (cause 3) |
| rpcport | 🔴 | ✗ | ✗ | does not build: `pmap_getport` (cause 3) |
| rpcscan | 🔴 | ✗ | ✗ | does not build: `pmap_getport` (cause 3) |
| rpcudp | 🔴 | ✗ | ✗ | does not build: `clnt_call` (cause 3) |
| rsort | 🔴 | ✗ | ✗ | does not build: `clnt_call` (cause 3) |
| service | 🟢 | ✗ | ✗ | `telnet tcp` → 23 |
| tcprecv | 🟢 | ✗ | ✗ | file transfer over loopback, file identical |
| tcpsend | 🟢 | ✗ | ✗ | file transfer over loopback, file identical |
| telnet | 🟡 | ✗ | ✗ | waits for input after the connection attempt; not checked further without a server |
| tftp | 🟡 | ✗ | ✗ | only the start checked (no TFTP server) |

## Missing compared with the reference system

Commands of the reference system that Q9-Tools does not have yet (not available on any architecture yet; the aim is all three architectures). The column "Reference" tells in which line of the reference system the command exists: 68k, x86 or both.

| Tool | 68k | x86 | ARM64 | Reference | Purpose |
|---|:-:|:-:|:-:|:-:|---|
| arp | ✗ | ✗ | ✗ | 68k + x86 | ARP table |
| bootpd | ✗ | ✗ | ✗ | 68k + x86 | BOOTP server |
| chat | ✗ | ✗ | ✗ | 68k | modem dialogue for PPP |
| dhcp | ✗ | ✗ | ✗ | 68k + x86 | DHCP client |
| dird | ✗ | ✗ | ✗ | 68k | RPC directory server (counterpart of rdir) |
| exportfs | ✗ | ✗ | ✗ | 68k + x86 | NFS exports |
| ftp | ✗ | ✗ | ✗ | 68k + x86 | FTP client |
| ftpd | ✗ | ✗ | ✗ | 68k + x86 | FTP server |
| ftpdc | ✗ | ✗ | ✗ | 68k + x86 | FTP server per connection |
| hawkview | ✗ | ✗ | ✗ | x86 | unknown |
| idbdump | ✗ | ✗ | ✗ | 68k + x86 | dump the network data module (depends on the /etc decision) |
| idbgen | ✗ | ✗ | ✗ | 68k + x86 | create the network data module (depends on the /etc decision) |
| ipstart | ✗ | ✗ | ✗ | 68k + x86 | start the IP stack |
| mbdump | ✗ | ✗ | ✗ | 68k + x86 | dump network buffers |
| mbinstall | ✗ | ✗ | ✗ | 68k + x86 | install network buffers |
| mbinstall_csl | ✗ | ✗ | ✗ | x86 | install network buffers (variant) |
| mbufsys | ✗ | ✗ | ✗ | x86 | unknown |
| mbufusr | ✗ | ✗ | ✗ | x86 | unknown |
| mountd | ✗ | ✗ | ✗ | 68k + x86 | NFS mount server |
| msgd | ✗ | ✗ | ✗ | 68k + x86 | RPC message server (counterpart of rmsg) |
| ndbmod | ✗ | ✗ | ✗ | 68k + x86 | change the network data module (depends on the /etc decision) |
| ndpio | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| nfsc | ✗ | ✗ | ✗ | 68k + x86 | NFS client |
| nfsd | ✗ | ✗ | ✗ | 68k + x86 | NFS server |
| nfsstat | ✗ | ✗ | ✗ | 68k + x86 | NFS statistics |
| pcnfsd | ✗ | ✗ | ✗ | 68k + x86 | PC NFS authentication server |
| portmap | ✗ | ✗ | ✗ | 68k + x86 | RPC port mapper |
| pppauth | ✗ | ✗ | ✗ | 68k + x86 | PPP authentication |
| pppd | ✗ | ✗ | ✗ | 68k + x86 | PPP daemon |
| rcopy | ✗ | ✗ | ✗ | 68k | unknown |
| rexd | ✗ | ✗ | ✗ | 68k | remote execution server |
| rexdc | ✗ | ✗ | ✗ | 68k | remote execution per connection |
| rload | ✗ | ✗ | ✗ | 68k | unknown |
| routed | ✗ | ✗ | ✗ | 68k + x86 | routing daemon |
| router | ✗ | ✗ | ✗ | x86 | unknown |
| rpcdump | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| rpchost | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| rpr | ✗ | ✗ | ✗ | 68k | unknown |
| rstatd | ✗ | ✗ | ✗ | 68k + x86 | RPC statistics server |
| rup | ✗ | ✗ | ✗ | 68k + x86 | host status |
| rusers | ✗ | ✗ | ✗ | 68k + x86 | remote users |
| rusersd | ✗ | ✗ | ✗ | 68k + x86 | remote users server |
| showmount | ✗ | ✗ | ✗ | 68k + x86 | NFS mounts |
| sortd | ✗ | ✗ | ✗ | 68k | RPC sort server (counterpart of rsort) |
| spfndpd | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| spfndpdc | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| spfnppd | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| spfnppdc | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| spray | ✗ | ✗ | ✗ | 68k | RPC load test |
| sprayd | ✗ | ✗ | ✗ | 68k | RPC load test server |
| telnetd | ✗ | ✗ | ✗ | 68k + x86 | Telnet server |
| telnetdc | ✗ | ✗ | ✗ | 68k + x86 | Telnet server per connection |
| tftpd | ✗ | ✗ | ✗ | 68k + x86 | TFTP server |
| tftpdc | ✗ | ✗ | ✗ | 68k + x86 | TFTP server per connection |
| undpd | ✗ | ✗ | ✗ | 68k + x86 | unknown |
| undpdc | ✗ | ✗ | ✗ | 68k + x86 | unknown |
