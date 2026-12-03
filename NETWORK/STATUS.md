# Q9-Tools NETWORK – status

German version: [STATUS_de.md](STATUS_de.md)

Overview: [../STATUS.md](../STATUS.md)

As of 2026-12-03. 68k: built with profile `AQQ` against the C library of Q9-QCC `main` (fe519a0) with the fix of Q9-QCC PR #43, checked in the Q9-Flux emulator (68030).

## Legend

| Mark | Meaning |
|---|---|
| 🟢 | builds, starts, a typical call gives the expected result |
| 🟡 | builds and starts, but limited (function incomplete, output wrong, or only the start checked) |
| 🔴 | does not build, or the core function fails |
| ⚪ | no Q9 target (host-only tool) |
| ✗ | not available yet for this architecture |

No Q9/x86 tool is available yet: the SDK has no x86 headers and no x86 C library; so far only test builds of the objects exist (docs/X86_PORTING_STATUS.md).

The causes 1 to 6 named in the notes are explained in [../STATUS.md](../STATUS.md#common-causes).

## Tools

| Tool | 68k | x86 | ARM64 | Cause / note |
|---|:-:|:-:|:-:|---|
| beam | 🟡 | ✗ | ✗ | sends, but reports 2 packets sent for a count of 1 |
| bootptest | 🟡 | ✗ | ✗ | only the start checked (no BOOTP server) |
| bootpwait | 🟡 | ✗ | ✗ | only the start checked (no BOOTP server) |
| host | 🟢 | ✗ | ✗ | `localhost` → 127.0.0.1 |
| hostconf | 🔴 | ✗ | ✗ | does not build: `endhostconfent` (cause 2) |
| ifconfig | 🔴 | ✗ | ✗ | "can't read address for en0" – the interface query fails, cause open |
| inetd | 🔴 | ✗ | ✗ | does not build: `getinetdent` (cause 2) |
| intent | 🔴 | ✗ | ✗ | does not build: `endintent` (cause 2) |
| mrecv | 🟢 | ✗ | ✗ | receives the message of msend over multicast (needs cause 1 fixed) |
| msend | 🟢 | ✗ | ✗ | message received by mrecv |
| netstat | 🔴 | ✗ | ✗ | does not build: `endroutent` (cause 2) |
| ping | 🟡 | ✗ | ✗ | the reply arrives, but the sender is shown as 0.0.0.0 |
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

Commands of the reference system that Q9-Tools does not have yet (not available on any architecture).

| Tool | 68k | x86 | ARM64 | Purpose |
|---|:-:|:-:|:-:|---|
| arp | ✗ | ✗ | ✗ | ARP table |
| bootpd | ✗ | ✗ | ✗ | BOOTP server |
| chat | ✗ | ✗ | ✗ | modem dialogue for PPP |
| dhcp | ✗ | ✗ | ✗ | DHCP client |
| dird | ✗ | ✗ | ✗ | RPC directory server (counterpart of rdir) |
| exportfs | ✗ | ✗ | ✗ | NFS exports |
| ftp | ✗ | ✗ | ✗ | FTP client |
| ftpd | ✗ | ✗ | ✗ | FTP server |
| ftpdc | ✗ | ✗ | ✗ | FTP server per connection |
| idbdump | ✗ | ✗ | ✗ | dump the network data module (depends on the /etc decision) |
| idbgen | ✗ | ✗ | ✗ | create the network data module (depends on the /etc decision) |
| ipstart | ✗ | ✗ | ✗ | start the IP stack |
| mbdump | ✗ | ✗ | ✗ | dump network buffers |
| mbinstall | ✗ | ✗ | ✗ | install network buffers |
| mountd | ✗ | ✗ | ✗ | NFS mount server |
| msgd | ✗ | ✗ | ✗ | RPC message server (counterpart of rmsg) |
| ndbmod | ✗ | ✗ | ✗ | change the network data module (depends on the /etc decision) |
| ndpio | ✗ | ✗ | ✗ | – |
| nfsc | ✗ | ✗ | ✗ | NFS client |
| nfsd | ✗ | ✗ | ✗ | NFS server |
| nfsstat | ✗ | ✗ | ✗ | NFS statistics |
| pcnfsd | ✗ | ✗ | ✗ | PC NFS authentication server |
| portmap | ✗ | ✗ | ✗ | RPC port mapper |
| pppauth | ✗ | ✗ | ✗ | PPP authentication |
| pppd | ✗ | ✗ | ✗ | PPP daemon |
| rcopy | ✗ | ✗ | ✗ | – |
| rexd | ✗ | ✗ | ✗ | remote execution server |
| rexdc | ✗ | ✗ | ✗ | remote execution per connection |
| rload | ✗ | ✗ | ✗ | – |
| routed | ✗ | ✗ | ✗ | routing daemon |
| rpcdump | ✗ | ✗ | ✗ | – |
| rpchost | ✗ | ✗ | ✗ | – |
| rpr | ✗ | ✗ | ✗ | – |
| rstatd | ✗ | ✗ | ✗ | RPC statistics server |
| rup | ✗ | ✗ | ✗ | host status |
| rusers | ✗ | ✗ | ✗ | remote users |
| rusersd | ✗ | ✗ | ✗ | remote users server |
| showmount | ✗ | ✗ | ✗ | NFS mounts |
| sortd | ✗ | ✗ | ✗ | RPC sort server (counterpart of rsort) |
| spfndpd | ✗ | ✗ | ✗ | – |
| spfndpdc | ✗ | ✗ | ✗ | – |
| spfnppd | ✗ | ✗ | ✗ | – |
| spfnppdc | ✗ | ✗ | ✗ | – |
| spray | ✗ | ✗ | ✗ | RPC load test |
| sprayd | ✗ | ✗ | ✗ | RPC load test server |
| telnetd | ✗ | ✗ | ✗ | Telnet server |
| telnetdc | ✗ | ✗ | ✗ | Telnet server per connection |
| tftpd | ✗ | ✗ | ✗ | TFTP server |
| tftpdc | ✗ | ✗ | ✗ | TFTP server per connection |
| undpd | ✗ | ✗ | ✗ | – |
| undpdc | ✗ | ✗ | ✗ | – |
