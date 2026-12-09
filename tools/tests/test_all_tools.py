#!/usr/bin/env python3
#--------------------------------------------------------------------------------------------------
# File:        test_all_tools.py
#
# Description: Automated start (-?) and functional test suite for Q9-Tools across host, 68k
#              (Q9-Flux-68k emulator) and ARM64 (flux-q9-arm64) targets. All external tool paths
#              are configurable via CLI flags or environment variables; emulator runs always
#              operate on temporary image copies and never modify original images.
# Owner:       gud / afoe
# Version:     0.10
#
# This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
#
# Edition History
#---------+-----+--------------------------------------------------------------------------+------
# Date    | Ver.| Description                                                              | By
#---------+-----+--------------------------------------------------------------------------+------
# 26-12-07| 0.10| Initial version (host, 68k and ARM64 start/function test suite)          | gud
#---------+-----+--------------------------------------------------------------------------+------

import argparse
import json
import os
import pty
import re
import select
import shutil
import subprocess
import sys
import tempfile
import time
from dataclasses import dataclass, asdict
from pathlib import Path
from typing import Dict, List, Optional, Sequence, Tuple

HERE = Path(__file__).resolve().parent
REPO_ROOT = HERE.parents[1]

# Complete Q9-Tools catalog grouped by repository directory.
TOOL_GROUPS: Dict[str, List[str]] = {
    "SYSTEM": [
        "attr", "binex", "break", "build", "chown", "cmp", "copy", "count",
        "date", "dcheck", "deiniz", "del", "deldir", "devs", "dir", "dump",
        "echo", "events", "fixmod", "free", "grep", "help", "hostname",
        "ident", "iniz", "link", "list", "load", "makdir", "mbr", "mdir",
        "mfree", "mv", "paths", "pd", "pr", "printenv", "procs", "qid",
        "qsort", "rename", "save", "setime", "sleep", "tee", "touch", "tr",
        "unlink", "what",
    ],
    "UNIX": [
        "banner", "calendar", "cat", "chmod", "df", "du", "ls", "man", "ps", "rm",
        "tree", "uniq", "uptime", "version", "wc", "whereis", "who",
    ],
    "NETWORK": [
        "beam", "bootptest", "bootpwait", "host", "hostconf", "ifconfig",
        "inetd", "intent", "mrecv", "msend", "netstat", "ping", "proto",
        "rdir", "rmsg", "route", "routectl", "rpcinfo", "rpcmap", "rpcnull",
        "rpcport", "rpcscan", "rpcudp", "rsort", "service", "tcprecv",
        "tcpsend", "telnet", "tftp",
    ],
    "MEDIA": [
        "mixer", "modplay", "mp3play", "opmplay",
    ],
    "DEVELOPMENT": [
        "iso2kr", "kr2iso", "xiz",
    ],
}

# Functional test definitions for 68k (run inside q9t in a single emulator session).
# Each entry is self-contained using fixtures prepared at session start (a.txt, b.txt, sub0)
# so --tool <name> works identically for single tools and full runs.
FUNC_TESTS_68K: Dict[str, Tuple[str, str]] = {
    "echo":     ("{cmd} q9_echo_ok", r"q9_echo_ok"),
    "makdir":   ("{cmd} sub1", r""),
    "dir":      ("{cmd} .", r"sub0"),
    "touch":    ("{cmd} f_touch.txt", r""),
    "copy":     ("{cmd} a.txt f_copy.txt", r""),
    "list":     ("{cmd} a.txt", r"alpha"),
    "cmp":      ("{cmd} a.txt b.txt", r"(files match|None|no diff|differences: 0|^$)"),
    "count":    ("{cmd} a.txt", r"\b3\b"),
    "grep":     ("{cmd} beta a.txt", r"beta"),
    "dump":     ("{cmd} a.txt", r"616c|61 6c"),
    "attr":     ("{cmd} a.txt", r"(r|w|-){4,}"),
    "chown":    ("{cmd} 0.0 a.txt", r""),
    "rename":   ("{cmd} r1.txt r2.txt", r""),
    "mv":       ("{cmd} m1.txt sub0/m2.txt", r""),
    "del":      ("{cmd} d1.txt", r""),
    "deldir":   ("{cmd} sub_del", r""),
    "date":     ("{cmd}", r"\d{2}:\d{2}:\d{2}|\d{4}"),
    "devs":     ("{cmd}", r"(term|dd|scf|rbf)"),
    "events":   ("{cmd}", r"(Event|Name|Id|Value|events|none)"),
    "free":     ("{cmd}", r"(free|Free|sectors|Sectors|bytes|KB|MB)"),
    "ident":    ("{cmd} -m ioman", r"(ioman|Edition|Module|Size|CRC)"),
    "mbr":      ("{cmd} /dd@", r"(RBF|MBR|sector|partition|dd)"),
    "mdir":     ("{cmd}", r"(ioman|init|sysgo)"),
    "mfree":    ("{cmd}", r"(free|Free|bytes|KB|segments|Total)"),
    "paths":    ("{cmd}", r"(term|dd|0|1|2|path)"),
    "pd":       ("{cmd}", r"(q9t|dd)"),
    "pr":       ("{cmd} a.txt", r"alpha"),
    "printenv": ("{cmd}", r"="),
    "procs":    ("{cmd}", r"(sysgo|shell|procs|Id|PID)"),
    "qid":      ("{cmd} fmod_copy", r"(Header for:|Type:|Qecho)"),
    "qsort":    ("{cmd} a.txt", r"alpha"),
    "tee":      ("{cmd} t.txt <a.txt", r"alpha"),
    "tr":       ("{cmd} a-z A-Z <a.txt", r"ALPHA"),
    "what":     ("{cmd} /dd/CMDS/Qecho", r"(Qecho|echo|Edition|@|#|$)"),
    "sleep":    ("{cmd} 1", r""),
    "binex":    ("{cmd} a.txt srec.out", r""),
    "save":     ("{cmd} saved_echo Qecho", r""),
    "fixmod":   ("{cmd} -u fmod_copy", r""),
    "link":     ("{cmd} ioman", r""),
    "unlink":   ("{cmd} ioman", r""),
    "load":     ("{cmd} /dd/CMDS/Qecho", r""),
    "iniz":     ("{cmd} /n0", r""),
    "deiniz":   ("{cmd} /n0", r""),
    "host":     ("{cmd} localhost", r"127\.0\.0\.1"),
    "proto":    ("{cmd} tcp", r"\b6\b"),
    "service":  ("{cmd} telnet tcp", r"\b23\b"),
    "ifconfig": ("{cmd} lo0", r"(127\.0\.0\.1|lo0|LOOPBACK)"),
    "ping":     ("{cmd} -c 1 127.0.0.1", r"(127\.0\.0\.1|bytes from|received)"),
    # UNIX group
    "banner":   ("{cmd} -c @ Q9", r"@   @"),     # '#' at a line end would look like the prompt
    "calendar": ("{cmd} -f a.txt", r""),
    "cat":      ("{cmd} -n a.txt", r"2\s+beta"),
    "chmod":    ("{cmd} -v 644 b.txt", r"mode of 'b\.txt'"),
    "df":       ("{cmd}", r"Filesystem.*Mounted on"),
    "du":       ("{cmd} -s .", r"^\d+\s+\.$"),
    "ls":       ("{cmd} -l", r"-rw.*a\.txt"),
    "man":      ("{cmd} -w no_such_page", r"No manual entry for no_such_page"),
    "ps":       ("{cmd} -ef", r"PID\s+PPID.*CMD"),
    "rm":       ("{cmd} -v u1.txt", r"removed 'u1\.txt'"),
    "tree":     ("{cmd} .", r"\d+ director(y|ies), \d+ files?"),
    "uniq":     ("{cmd} -c a.txt", r"1 alpha"),
    "uptime":   ("{cmd}", r"up .*user"),
    "version":  ("{cmd} -s", r"^Q9$"),
    "wc":       ("{cmd} -l a.txt", r"\b3 a\.txt"),
    "whereis":  ("{cmd} -b {cmd}", r"/CMDS/"),
    "who":      ("{cmd} -H", r"NAME\s+LINE\s+TIME"),
}

# Functional test definitions for ARM64 (read-only /dd via flux-q9-arm64 --readonly).
FUNC_TESTS_ARM64: Dict[str, Tuple[str, str]] = {
    "echo":   ("echo q9_arm64_ok", r"q9_arm64_ok"),
    "dir":    ("dir /dd", r"(CMDS|SYS)"),
    "date":   ("date", r"\d{2}:\d{2}:\d{2}|\d{4}"),
    "ident":  ("ident -m init", r"(init|Edition|Module|Size|CRC|Type)"),
    "mdir":   ("mdir", r"(init|shell|ioman|kernel|Module)"),
    "mfree":  ("mfree", r"(free|Free|KB|KiB|bytes|Total)"),
    "procs":  ("procs", r"(shell|procs|PID|Id|sysgo)"),
    "sleep":  ("sleep 1", r""),
    "tmode":  ("tmode", r"(echo|alf|scf|term|baud|options)"),
    "what":   ("what /dd/CMDS/echo", r"(echo|Q9|Edition|$)"),
    "count":  ("count /dd/CMDS/echo", r"\d+"),
    "dump":   ("dump /dd/CMDS/echo", r"[0-9a-fA-F]{4}"),
    "cmp":    ("cmp /dd/CMDS/echo /dd/CMDS/echo", r"(None|no diff|0|^$)"),
    "link":   ("link init", r""),
    "unlink": ("unlink init", r""),
}

# Patterns indicating a clean usage/help response from -? (not a crash or missing module).
CRASH_RE = re.compile(
    r"(Error #000:221|module not found|Bus Error|Address Error|Illegal Instruction|"
    r"Segmentation fault|killed by trap|panic|PANIC|TIMEOUT)",
    re.IGNORECASE,
)


@dataclass
class ToolResult:
    target: str
    group: str
    tool: str
    status: str         # PASS, START-ONLY, SKIP, FAIL
    detail: str = ""
    elapsed_s: float = 0.0


#--------------------------------------------------------------------------------------------------
# Function:    PtySession
# Description: Minimal PTY-backed interactive session for 68k and ARM64 emulators using only the
#              Python standard library (pty + select). Always enforces per-command timeouts.
#--------------------------------------------------------------------------------------------------
class PtySession:
    def __init__(self, argv: Sequence[str], cwd: Optional[Path] = None,
                 env: Optional[Dict[str, str]] = None) -> None:
        self.master, slave = pty.openpty()
        self.proc = subprocess.Popen(
            list(argv),
            cwd=str(cwd) if cwd else None,
            env=env,
            stdin=slave,
            stdout=slave,
            stderr=slave,
            close_fds=True,
        )
        os.close(slave)
        self.buf = ""

    def read_until(self, pattern: str, timeout: float) -> Tuple[bool, str]:
        rx = re.compile(pattern, re.MULTILINE)
        deadline = time.monotonic() + timeout
        collected = ""
        while time.monotonic() < deadline:
            m = rx.search(self.buf)
            if m:
                idx = m.end()
                collected += self.buf[:idx]
                self.buf = self.buf[idx:]
                return True, collected
            rem = max(0.05, min(0.25, deadline - time.monotonic()))
            r, _, _ = select.select([self.master], [], [], rem)
            if r:
                try:
                    chunk = os.read(self.master, 4096)
                except OSError:
                    break
                if not chunk:
                    break
                self.buf += chunk.decode("latin1", errors="replace")
            elif self.proc.poll() is not None:
                break
        collected += self.buf
        self.buf = ""
        return False, collected

    def send(self, text: str, slow: bool = False) -> None:
        data = text.encode("latin1", errors="replace")
        if not slow:
            os.write(self.master, data)
            return
        for b in data:
            os.write(self.master, bytes([b]))
            time.sleep(0.002)

    def run_cmd(self, cmd: str, prompt_re: str, timeout: float, slow: bool = True) -> Tuple[bool, str]:
        self.send(cmd + "\r", slow=slow)
        ok, out = self.read_until(prompt_re, timeout)
        clean = out.replace("\r\n", "\n").replace("\r", "\n")
        return ok, clean

    def close(self, quit_seq: Optional[bytes] = None) -> None:
        try:
            if quit_seq and self.proc.poll() is None:
                os.write(self.master, quit_seq)
                self.proc.wait(timeout=3)
        except Exception:
            pass
        try:
            if self.proc.poll() is None:
                self.proc.terminate()
                self.proc.wait(timeout=3)
        except Exception:
            try:
                self.proc.kill()
            except Exception:
                pass
        try:
            os.close(self.master)
        except OSError:
            pass


#--------------------------------------------------------------------------------------------------
# Function:    select_tools
# Description: Filter the tool catalog by requested groups and optional explicit tool names.
# Parameter:   groups                                list of group names (or empty for all)
#              tools                                 list of tool names (or empty for all)
# Return:      list of (group, tool) tuples
#--------------------------------------------------------------------------------------------------
def select_tools(groups: Sequence[str], tools: Sequence[str]) -> List[Tuple[str, str]]:
    want_groups = {g.upper() for g in groups} if groups else set(TOOL_GROUPS.keys())
    want_tools = {t.lower() for t in tools} if tools else None
    out: List[Tuple[str, str]] = []
    for grp, names in TOOL_GROUPS.items():
        if grp not in want_groups:
            continue
        for name in names:
            if want_tools is not None and name.lower() not in want_tools:
                continue
            out.append((grp, name))
    return out


#--------------------------------------------------------------------------------------------------
# Function:    run_host_tests
# Description: Build and test host tools in DEVELOPMENT/ (iso2kr, kr2iso, xiz) in a temporary
#              directory with start and deterministic functional roundtrip checks.
# Parameter:   selected                              filtered (group, tool) list
#              work                                  temporary working directory
#              timeout                               per-command timeout in seconds
# Return:      list of ToolResult
#--------------------------------------------------------------------------------------------------
def run_host_tests(selected: Sequence[Tuple[str, str]], work: Path, timeout: float) -> List[ToolResult]:
    results: List[ToolResult] = []
    host_dir = work / "host"
    host_dir.mkdir(parents=True, exist_ok=True)
    host_tools = {"iso2kr", "kr2iso", "xiz"}
    cc = os.environ.get("CC", "cc")

    for grp, tool in selected:
        if tool not in host_tools:
            continue
        t0 = time.monotonic()
        if tool == "iso2kr":
            bin_path = host_dir / "iso2kr"
            src = REPO_ROOT / "DEVELOPMENT/iso2kr/iso2kr.c"
            sample = REPO_ROOT / "DEVELOPMENT/iso2kr/example_iso.c"
            out_c = host_dir / "out_kr.c"
            try:
                subprocess.run([cc, "-std=c99", "-O2", str(src), "-o", str(bin_path)],
                               check=True, capture_output=True, text=True, timeout=timeout)
                r = subprocess.run([str(bin_path), str(sample), str(out_c)],
                                   capture_output=True, text=True, timeout=timeout)
                text = out_c.read_text(encoding="latin1", errors="replace") if out_c.exists() else ""
                if r.returncode == 0 and len(text) > 50 and "/*" in text:
                    results.append(ToolResult("host", grp, tool, "PASS",
                                              "built + converted example_iso.c", time.monotonic() - t0))
                else:
                    results.append(ToolResult("host", grp, tool, "FAIL",
                                              f"rc={r.returncode} stderr={r.stderr.strip()}",
                                              time.monotonic() - t0))
            except Exception as exc:
                results.append(ToolResult("host", grp, tool, "FAIL", str(exc), time.monotonic() - t0))

        elif tool == "kr2iso":
            bin_path = host_dir / "kr2iso"
            src = REPO_ROOT / "DEVELOPMENT/kr2iso/kr2iso.c"
            sample = REPO_ROOT / "DEVELOPMENT/iso2kr/example_kr.c"
            out_c = host_dir / "out_iso.c"
            try:
                subprocess.run([cc, "-std=c99", "-O2", str(src), "-o", str(bin_path)],
                               check=True, capture_output=True, text=True, timeout=timeout)
                r = subprocess.run([str(bin_path), str(sample), str(out_c)],
                                   capture_output=True, text=True, timeout=timeout)
                text = out_c.read_text(encoding="latin1", errors="replace") if out_c.exists() else ""
                if r.returncode == 0 and len(text) > 50 and "(" in text:
                    results.append(ToolResult("host", grp, tool, "PASS",
                                              "built + converted example_kr.c", time.monotonic() - t0))
                else:
                    results.append(ToolResult("host", grp, tool, "FAIL",
                                              f"rc={r.returncode} stderr={r.stderr.strip()}",
                                              time.monotonic() - t0))
            except Exception as exc:
                results.append(ToolResult("host", grp, tool, "FAIL", str(exc), time.monotonic() - t0))

        elif tool == "xiz":
            bin_path = host_dir / "xiz"
            src = REPO_ROOT / "DEVELOPMENT/xiz/xiz.c"
            test_sh = REPO_ROOT / "DEVELOPMENT/xiz/tests/run_tests.sh"
            try:
                subprocess.run([cc, "-std=c11", "-O2", str(src), "-o", str(bin_path)],
                               check=True, capture_output=True, text=True, timeout=timeout)
                r_help = subprocess.run([str(bin_path), "-?"],
                                        capture_output=True, text=True, timeout=timeout)
                help_out = (r_help.stdout + r_help.stderr)
                if "xiz" not in help_out.lower():
                    results.append(ToolResult("host", grp, tool, "FAIL",
                                              "unexpected -? output", time.monotonic() - t0))
                    continue
                if test_sh.is_file():
                    r_tst = subprocess.run(["sh", str(test_sh)],
                                           cwd=str(REPO_ROOT / "DEVELOPMENT/xiz/tests"),
                                           capture_output=True, text=True, timeout=max(timeout, 30.0))
                    if r_tst.returncode == 0:
                        results.append(ToolResult("host", grp, tool, "PASS",
                                                  "built + -? + xiz/tests/run_tests.sh OK",
                                                  time.monotonic() - t0))
                    else:
                        results.append(ToolResult("host", grp, tool, "FAIL",
                                                  f"xiz tests failed rc={r_tst.returncode}",
                                                  time.monotonic() - t0))
                else:
                    results.append(ToolResult("host", grp, tool, "START-ONLY",
                                              "built + -? OK", time.monotonic() - t0))
            except Exception as exc:
                results.append(ToolResult("host", grp, tool, "FAIL", str(exc), time.monotonic() - t0))
    return results


#--------------------------------------------------------------------------------------------------
# Function:    find_68k_binary
# Description: Locate a built 68k tool binary in cmds_dir, checking both <name> and Q<name>.
# Parameter:   cmds_dir                              directory with built 68k tool binaries
#              tool                                  canonical tool name
# Return:      Path or None
#--------------------------------------------------------------------------------------------------
def find_68k_binary(cmds_dir: Path, tool: str) -> Optional[Path]:
    for cand in (f"Q{tool}", tool, tool.upper()):
        p = cmds_dir / cand
        if p.is_file():
            return p
    return None


#--------------------------------------------------------------------------------------------------
# Function:    copy_disk_image
# Description: Create a private writable copy of a disk image (using copy-on-write when supported).
# Parameter:   src                                   source image file
#              dst                                   destination copy path
# Return:      None
#--------------------------------------------------------------------------------------------------
def copy_disk_image(src: Path, dst: Path) -> None:
    r = subprocess.run(["cp", "-c", str(src), str(dst)], capture_output=True)
    if r.returncode != 0:
        shutil.copy2(src, dst)


#--------------------------------------------------------------------------------------------------
# Function:    run_68k_tests
# Description: Stage built 68k tools into a temporary copy of the 68k system image, boot one
#              bundled Q9-Flux-68k session and execute start (-?) + functional tests per tool.
# Parameter:   selected                              filtered (group, tool) list
#              args                                  parsed CLI arguments
#              work                                  temporary working directory
# Return:      list of ToolResult
#--------------------------------------------------------------------------------------------------
def run_68k_tests(selected: Sequence[Tuple[str, str]], args: argparse.Namespace,
                  work: Path) -> List[ToolResult]:
    results: List[ToolResult] = []
    cmds_dir = Path(args.cmds_dir) if args.cmds_dir else None
    flux_dir = Path(args.flux_68k) if args.flux_68k else None
    img_src = Path(args.image_68k) if args.image_68k else None
    rom_src = Path(args.rom_68k) if args.rom_68k else None
    disk_tool = Path(args.disk_tool) if args.disk_tool else None

    missing: List[str] = []
    if not cmds_dir or not cmds_dir.is_dir():
        missing.append("cmds-dir (--cmds-dir / Q9SDK)")
    if not flux_dir or not (flux_dir / "build/macos/q9.exe").is_file():
        missing.append("emulator (--flux-68k / Q9_FLUX)")
    if not img_src or not img_src.is_file():
        missing.append("image (--image-68k / Q9_TARGET_IMAGE)")
    if not rom_src or not rom_src.is_file():
        missing.append("rom (--rom-68k / Q9_ROM_IMAGE)")
    if not disk_tool or not disk_tool.is_file():
        missing.append("disk-tool (--disk-tool / Q9_TOOLSHED)")
    if not args.user or not args.password:
        missing.append("login (--user/--password or Q9_TARGET_USER/Q9_TARGET_PASSWORD)")

    if missing:
        reason = "missing 68k prerequisites: " + ", ".join(missing)
        return [ToolResult("68k", grp, tool, "SKIP", reason) for grp, tool in selected]

    assert cmds_dir and flux_dir and img_src and rom_src and disk_tool

    # Stage temporary image copy and inject selected built binaries.
    img_copy = work / "q9_68k_test.hda"
    copy_disk_image(img_src, img_copy)

    staged: List[Tuple[str, str, str]] = []     # (group, tool, target_cmd_name)
    for grp, tool in selected:
        if tool in ("iso2kr", "kr2iso"):
            results.append(ToolResult("68k", grp, tool, "SKIP", "host-only tool"))
            continue
        bpath = find_68k_binary(cmds_dir, tool)
        if bpath is None:
            results.append(ToolResult("68k", grp, tool, "SKIP", "not built in cmds-dir"))
            continue
        cmd_name = bpath.name
        r1 = subprocess.run([str(disk_tool), "copy", "-r", str(bpath), f"{img_copy},/CMDS/{cmd_name}"],
                            capture_output=True, text=True)
        r2 = subprocess.run([str(disk_tool), "attr", f"{img_copy},/CMDS/{cmd_name}",
                             "-e", "-w", "-r", "-pe", "-pr"],
                            capture_output=True, text=True)
        if r1.returncode != 0 or r2.returncode != 0:
            results.append(ToolResult("68k", grp, tool, "FAIL",
                                      f"staging failed: {r1.stderr.strip()} {r2.stderr.strip()}"))
            continue
        staged.append((grp, tool, cmd_name))

    if not staged:
        return results

    prompt_re = r"[#$] ?$"
    sess = PtySession(
        [str(flux_dir / "build/macos/q9.exe"), "--rom", str(rom_src), "--cf", str(img_copy)],
        cwd=flux_dir,
    )
    try:
        ok, boot_out = sess.read_until(r"devices online", timeout=60.0)
        if not ok:
            for grp, tool, _ in staged:
                results.append(ToolResult("68k", grp, tool, "FAIL", "emulator boot timeout"))
            return results

        # Log in.
        sess.send("\r")
        logged_in = False
        for _ in range(12):
            ok, chunk = sess.read_until(r"(User name\?:|Password[^\r\n]*:|[#$] ?$)", timeout=10.0)
            if not ok:
                sess.send("\r")
                continue
            if "User name?:" in chunk:
                sess.send(args.user + "\r")
            elif "Password" in chunk:
                sess.send(args.password + "\r")
            elif re.search(prompt_re, chunk, re.MULTILINE):
                logged_in = True
                break
        if not logged_in:
            for grp, tool, _ in staged:
                results.append(ToolResult("68k", grp, tool, "FAIL", "target login failed"))
            return results

        # Prepare isolated working directory + deterministic test fixtures.
        sess.run_cmd("makdir q9t", prompt_re, args.timeout)
        sess.run_cmd("chd q9t", prompt_re, args.timeout)
        sess.run_cmd("makdir sub0", prompt_re, args.timeout)
        sess.run_cmd("makdir sub_del", prompt_re, args.timeout)
        sess.run_cmd("del a.txt", prompt_re, args.timeout)
        sess.send("build a.txt\r", slow=True)
        ok_b, _ = sess.read_until(r"\? $", timeout=3.0)
        if ok_b:
            sess.send("alpha\rbeta\rgamma\r\r", slow=True)
            sess.read_until(prompt_re, args.timeout)
        else:
            sess.run_cmd("echo alpha >a.txt", prompt_re, args.timeout)
        sess.run_cmd("copy a.txt b.txt", prompt_re, args.timeout)
        sess.run_cmd("copy a.txt r1.txt", prompt_re, args.timeout)
        sess.run_cmd("copy a.txt m1.txt", prompt_re, args.timeout)
        sess.run_cmd("copy a.txt d1.txt", prompt_re, args.timeout)
        sess.run_cmd("copy a.txt u1.txt", prompt_re, args.timeout)
        sess.run_cmd("copy /dd/CMDS/Qecho fmod_copy", prompt_re, args.timeout)

        for grp, tool, cmd_name in staged:
            t0 = time.monotonic()
            ok, out = sess.run_cmd(f"{cmd_name} -?", prompt_re, args.timeout)
            if not ok:
                sess.send("\x03\r")
                sess.read_until(prompt_re, 2.0)
                results.append(ToolResult("68k", grp, tool, "FAIL",
                                          f"{cmd_name} -? timed out", time.monotonic() - t0))
                if args.verbose:
                    print(f"[68k] {cmd_name} ({tool}): FAIL (start timeout)", flush=True)
                continue
            if CRASH_RE.search(out):
                results.append(ToolResult("68k", grp, tool, "FAIL",
                                          f"{cmd_name} -? crashed/error", time.monotonic() - t0))
                if args.verbose:
                    print(f"[68k] {cmd_name} ({tool}): FAIL (start error)", flush=True)
                continue

            if tool not in FUNC_TESTS_68K:
                results.append(ToolResult("68k", grp, tool, "START-ONLY",
                                          f"{cmd_name} -? OK", time.monotonic() - t0))
                if args.verbose:
                    print(f"[68k] {cmd_name} ({tool}): START-ONLY", flush=True)
                continue

            tmpl, expect_re = FUNC_TESTS_68K[tool]
            fcmd = tmpl.format(cmd=cmd_name)
            ok2, out2 = sess.run_cmd(fcmd, prompt_re, args.timeout)
            if not ok2:
                sess.send("\x03\r")
                sess.read_until(prompt_re, 2.0)
                results.append(ToolResult("68k", grp, tool, "FAIL",
                                          f"func timeout: {fcmd}", time.monotonic() - t0))
                if args.verbose:
                    print(f"[68k] {cmd_name} ({tool}): FAIL (func timeout)", flush=True)
                continue
            if CRASH_RE.search(out2):
                results.append(ToolResult("68k", grp, tool, "FAIL",
                                          f"func error: {fcmd}", time.monotonic() - t0))
                if args.verbose:
                    print(f"[68k] {cmd_name} ({tool}): FAIL (func error)", flush=True)
                continue
            if expect_re and not re.search(expect_re, out2, re.IGNORECASE | re.MULTILINE):
                snippet = " ".join(out2.strip().splitlines()[-3:])[:100]
                results.append(ToolResult("68k", grp, tool, "FAIL",
                                          f"func mismatch ({fcmd}): {snippet}",
                                          time.monotonic() - t0))
                if args.verbose:
                    print(f"[68k] {cmd_name} ({tool}): FAIL (mismatch)", flush=True)
                continue
            results.append(ToolResult("68k", grp, tool, "PASS",
                                      f"-? + '{fcmd}' OK", time.monotonic() - t0))
            if args.verbose:
                print(f"[68k] {cmd_name} ({tool}): PASS", flush=True)
    finally:
        sess.close(quit_seq=b"\x1d")

    return results


#--------------------------------------------------------------------------------------------------
# Function:    run_arm64_tests
# Description: Boot flux-q9-arm64 --readonly against the ARM64 distribution root and run start (-?)
#              plus functional tests for every selected tool present in DD/CMDS/.
# Parameter:   selected                              filtered (group, tool) list
#              args                                  parsed CLI arguments
# Return:      list of ToolResult
#--------------------------------------------------------------------------------------------------
def run_arm64_tests(selected: Sequence[Tuple[str, str]], args: argparse.Namespace) -> List[ToolResult]:
    results: List[ToolResult] = []
    flux_bin = Path(args.flux_arm64) if args.flux_arm64 else None
    arm_root = Path(args.arm64_root) if args.arm64_root else None
    arm_img = Path(args.arm64_image) if args.arm64_image else None

    if (not flux_bin or not flux_bin.is_file() or
            not arm_root or not (arm_root / "CMDS").is_dir() or
            not arm_img or not arm_img.is_file()):
        return [ToolResult("arm64", grp, tool, "SKIP", "ARM64 emulator/distribution not configured")
                for grp, tool in selected]

    available: List[Tuple[str, str]] = []
    for grp, tool in selected:
        if (arm_root / "CMDS" / tool).is_file():
            available.append((grp, tool))
        else:
            results.append(ToolResult("arm64", grp, tool, "SKIP", "not present in ARM64 DD/CMDS"))

    if not available:
        return results

    prompt_re = r"q9> $"
    sess = PtySession([
        str(flux_bin),
        "--root", str(arm_root),
        "--image", str(arm_img),
        "--readonly",
    ])
    try:
        ok, _ = sess.read_until(prompt_re, timeout=20.0)
        if not ok:
            for grp, tool in available:
                results.append(ToolResult("arm64", grp, tool, "FAIL", "ARM64 boot timeout"))
            return results

        for grp, tool in available:
            t0 = time.monotonic()
            ok, out = sess.run_cmd(f"{tool} -?", prompt_re, args.timeout, slow=False)
            if not ok:
                results.append(ToolResult("arm64", grp, tool, "FAIL",
                                          f"{tool} -? timed out", time.monotonic() - t0))
                continue
            if CRASH_RE.search(out):
                results.append(ToolResult("arm64", grp, tool, "FAIL",
                                          f"{tool} -? error", time.monotonic() - t0))
                continue

            if tool not in FUNC_TESTS_ARM64:
                results.append(ToolResult("arm64", grp, tool, "START-ONLY",
                                          f"{tool} -? OK", time.monotonic() - t0))
                continue

            fcmd, expect_re = FUNC_TESTS_ARM64[tool]
            ok2, out2 = sess.run_cmd(fcmd, prompt_re, args.timeout, slow=False)
            if not ok2 or CRASH_RE.search(out2):
                results.append(ToolResult("arm64", grp, tool, "FAIL",
                                          f"func failed: {fcmd}", time.monotonic() - t0))
                continue
            if expect_re and not re.search(expect_re, out2, re.IGNORECASE | re.MULTILINE):
                snippet = " ".join(out2.strip().splitlines()[-3:])[:100]
                results.append(ToolResult("arm64", grp, tool, "FAIL",
                                          f"func mismatch ({fcmd}): {snippet}",
                                          time.monotonic() - t0))
                continue
            results.append(ToolResult("arm64", grp, tool, "PASS",
                                      f"-? + '{fcmd}' OK", time.monotonic() - t0))
    finally:
        sess.close(quit_seq=b"\x01x")

    return results


#--------------------------------------------------------------------------------------------------
# Function:    print_summary
# Description: Print a formatted per-target, per-group report table and totals.
# Parameter:   results                               list of ToolResult
# Return:      number of FAIL results
#--------------------------------------------------------------------------------------------------
def print_summary(results: Sequence[ToolResult]) -> int:
    print("")
    print(f"{'TARGET':<7} {'GROUP':<12} {'TOOL':<14} {'STATUS':<11} {'TIME':>6}  DETAIL")
    print("-" * 86)
    counts = {"PASS": 0, "START-ONLY": 0, "SKIP": 0, "FAIL": 0}
    for r in results:
        counts[r.status] = counts.get(r.status, 0) + 1
        print(f"{r.target:<7} {r.group:<12} {r.tool:<14} {r.status:<11} {r.elapsed_s:5.2f}s  {r.detail}")
    print("-" * 86)
    print(
        f"Summary: PASS={counts['PASS']}  START-ONLY={counts['START-ONLY']}  "
        f"SKIP={counts['SKIP']}  FAIL={counts['FAIL']}  TOTAL={len(results)}"
    )
    return counts["FAIL"]


#--------------------------------------------------------------------------------------------------
# Function:    parse_args
# Description: Parse CLI arguments with defaults drawn from environment variables.
# Parameter:   argv                                  CLI argument vector
# Return:      argparse.Namespace
#--------------------------------------------------------------------------------------------------
def parse_args(argv: Sequence[str]) -> argparse.Namespace:
    env = os.environ
    q9sdk = env.get("Q9SDK", "")
    flux_pi400 = env.get("Q9_FLUX_PI400", "")

    default_cmds = env.get("Q9_CMDS_DIR") or (
        str(Path(q9sdk) / "Q9/68K/CMDS_BY/AQQ") if q9sdk else ""
    )
    default_flux68k = env.get("Q9_FLUX_68K") or env.get("Q9_FLUX", "")
    default_flux_arm64 = env.get("Q9_FLUX_ARM64") or (
        str(Path(flux_pi400) / "bin/flux-q9-arm64") if flux_pi400 else ""
    )
    default_arm64_root = env.get("Q9_ARM64_ROOT") or (
        str(Path(q9sdk) / "DIST/ARM64/Pi400/DD") if q9sdk else ""
    )
    default_arm64_img = env.get("Q9_ARM64_IMAGE") or (
        str(Path(q9sdk) / "DIST/ARM64/Pi400/q9boot.elf") if q9sdk else ""
    )

    ap = argparse.ArgumentParser(
        description="Automated start (-?) and functional test suite for Q9-Tools."
    )
    ap.add_argument("--target", choices=["host", "68k", "arm64", "all"], default="all",
                    help="Target architecture(s) to test (default: all)")
    ap.add_argument("--group", action="append", default=[],
                    choices=["SYSTEM", "UNIX", "NETWORK", "MEDIA", "DEVELOPMENT"],
                    help="Limit to one or more tool groups")
    ap.add_argument("--tool", action="append", default=[],
                    help="Limit to one or more specific tool names")
    ap.add_argument("--cmds-dir", default=default_cmds,
                    help="Directory with built 68k tool binaries (default: $Q9SDK/Q9/68K/CMDS_BY/AQQ)")
    ap.add_argument("--flux-68k", default=default_flux68k,
                    help="Q9-Flux-68k directory (default: $Q9_FLUX_68K or $Q9_FLUX)")
    ap.add_argument("--image-68k", default=env.get("Q9_TARGET_IMAGE", ""),
                    help="68k base disk image (copied to temp before use)")
    ap.add_argument("--rom-68k", default=env.get("Q9_ROM_IMAGE", ""),
                    help="68k ROM image for Q9-Flux-68k")
    ap.add_argument("--disk-tool", default=env.get("Q9_TOOLSHED", ""),
                    help="Host RBF disk image utility (default: $Q9_TOOLSHED)")
    ap.add_argument("--user", default=env.get("Q9_TARGET_USER", ""),
                    help="68k target login user (default: $Q9_TARGET_USER)")
    ap.add_argument("--password", default=env.get("Q9_TARGET_PASSWORD", ""),
                    help="68k target login password (default: $Q9_TARGET_PASSWORD)")
    ap.add_argument("--flux-arm64", default=default_flux_arm64,
                    help="Path to flux-q9-arm64 launcher (default: $Q9_FLUX_PI400/bin/flux-q9-arm64)")
    ap.add_argument("--arm64-root", default=default_arm64_root,
                    help="ARM64 DD root directory (default: $Q9SDK/DIST/ARM64/Pi400/DD)")
    ap.add_argument("--arm64-image", default=default_arm64_img,
                    help="ARM64 q9boot.elf image (default: $Q9SDK/DIST/ARM64/Pi400/q9boot.elf)")
    ap.add_argument("--timeout", type=float, default=15.0,
                    help="Per-command timeout in seconds (default: 15)")
    ap.add_argument("--keep", action="store_true",
                    help="Keep temporary working directory after completion")
    ap.add_argument("--json", dest="json_path", default="",
                    help="Optional path to write machine-readable JSON report")
    ap.add_argument("--verbose", action="store_true",
                    help="Print per-command progress lines")
    return ap.parse_args(argv)


def main(argv: Sequence[str]) -> int:
    args = parse_args(argv)
    selected = select_tools(args.group, args.tool)
    if not selected:
        print("Error: no tools matched the given --group/--tool filter.", file=sys.stderr)
        return 2

    work = Path(tempfile.mkdtemp(prefix="q9tools-test-"))
    results: List[ToolResult] = []
    try:
        targets = ["host", "68k", "arm64"] if args.target == "all" else [args.target]
        if "host" in targets:
            results.extend(run_host_tests(selected, work, args.timeout))
        if "68k" in targets:
            results.extend(run_68k_tests(selected, args, work))
        if "arm64" in targets:
            results.extend(run_arm64_tests(selected, args))
    finally:
        if args.keep:
            print(f"Kept temporary working directory: {work}")
        else:
            shutil.rmtree(work, ignore_errors=True)

    fails = print_summary(results)
    if args.json_path:
        payload = {
            "target": args.target,
            "total": len(results),
            "fails": fails,
            "results": [asdict(r) for r in results],
        }
        Path(args.json_path).write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    return 1 if fails > 0 else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
