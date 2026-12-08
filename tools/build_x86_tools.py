#!/usr/bin/env python3
#--------------------------------------------------------------------------------------------------
# File:        build_x86_tools.py
#
# Description: Compile every tool to a Q9/x86 ROF with QCC and report link problems;
#              results go to out/x86-objects as TSV tables.
# Owner:       afoe / cla
# Version:     0.12
#
# This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
#
# Edition History
#---------+-----+--------------------------------------------------------------------------+-------
# Date    | Ver.| Description                                                              | By
#---------+-----+--------------------------------------------------------------------------+-------
# 26-11-17| 0.10| Initial version                                                          | cla
# 26-11-25| 0.11| File and function headers, comments in English                           | cla
# 26-12-02| 0.12| x86 library path Q9-QCLIB/x86 (Q9-QCC #29)                               | cla
#---------+-----+--------------------------------------------------------------------------+-------
"""Inventory all tool directories, build private ROFs and diagnose linking.

A linked-prototype is a QCC diagnostic container, not a final Q9/x86 executable.
Examples and scratch files in DEVELOPMENT/iso2kr/ are not program targets.
"""
import argparse
import csv
from pathlib import Path
import subprocess
import struct

ROOT = Path(__file__).resolve().parents[1]
QCC_ROOT = ROOT.parent / "Q9-QCC"
QCC_RUN = QCC_ROOT / "Q9-QCC"
OUT = ROOT / "out/x86-objects"
QLX = QCC_ROOT / "Q9-BACKEND-x86/q9-qlx86/build/qlx86"
CLIB = QCC_ROOT / "Q9-QCLIB/x86/build/qclib-native-candidate.r"

AREAS = ("SYSTEM", "NETWORK", "DEVELOPMENT")
HOST_TOOLS = {"iso2kr", "kr2iso"}

#--------------------------------------------------------------------------------------------------
# Function:    area_of
# Description: Name of the top-level area a tool directory belongs to.
# Parameter:   directory                               Path of the tool directory
# Return:      str                                     area name, e.g. SYSTEM
#--------------------------------------------------------------------------------------------------
def area_of(directory):
    return directory.parent.name

#--------------------------------------------------------------------------------------------------
# Function:    sources
# Description: Yield (directory, source) for every tool directory below SYSTEM, NETWORK
#              and DEVELOPMENT; source is None if a directory has no C source. Host tools
#              only build their main file.
# Parameter:   void                                    no parameter
# Return:      generator                               (Path, Path or None) tuples
#--------------------------------------------------------------------------------------------------
def sources():
    for directory in sorted(d for area in AREAS for d in (ROOT / area).iterdir()):
        if not directory.is_dir() or directory.name.startswith("."):
            continue
        if area_of(directory) == "DEVELOPMENT" and directory.name not in HOST_TOOLS | {"rdump", "qlib"}:
            continue  # other DEVELOPMENT tools (xiz) are not part of the x86 build
        if directory.name in HOST_TOOLS:
            main = directory / (directory.name + ".c")
            found = [main] if main.is_file() else []
        else:
            found = sorted(directory.glob("*.c"))
        if not found:
            yield directory, None
        for source in found:
            yield directory, source

#--------------------------------------------------------------------------------------------------
# Function:    table
# Description: Write a tab separated table with a header row.
# Parameter:   Path path                               output file
#              tuple header                            column names
#              list rows                               table rows
# Return:      None                                    no return
#--------------------------------------------------------------------------------------------------
def table(path, header, rows):
    with path.open("w", newline="") as file:
        writer = csv.writer(file, delimiter="\t", lineterminator="\n")
        writer.writerow(header)
        writer.writerows(rows)

#--------------------------------------------------------------------------------------------------
# Function:    private_symbols
# Description: Collect defined and referenced symbols of concatenated ROFs.
# Parameter:   bytes data                              ROF data
# Return:      tuple                                   (definitions, references) sets
#--------------------------------------------------------------------------------------------------
def private_symbols(data):
    """Read only QRX86's private series-999 ROF profile."""
    definitions, references = set(), set()
    at = 0

    #--------------------------------------------------------------------------------------------------
    # Function:    word
    # Description: Read a big-endian 32-bit value at the current offset.
    # Parameter:   void                                    no parameter
    # Return:      int                                     value
    #--------------------------------------------------------------------------------------------------
    def word():
        nonlocal at
        value = struct.unpack_from(">I", data, at)[0]
        at += 4
        return value

    #--------------------------------------------------------------------------------------------------
    # Function:    name
    # Description: Read a NUL terminated ASCII name at the current offset.
    # Parameter:   void                                    no parameter
    # Return:      str                                     name
    #--------------------------------------------------------------------------------------------------
    def name():
        nonlocal at
        end = data.index(b"\0", at)
        value = data[at:end].decode("ascii")
        at = end + 1
        return value
    while at < len(data):
        if data[at:at+4] != b"\xde\xad\xfa\xce" or struct.unpack_from(">H", data, at+10)[0] != 999:
            raise ValueError("unsupported ROF profile in symbol inventory")
        data_size = struct.unpack_from(">I", data, at+24)[0]
        code_size = struct.unpack_from(">I", data, at+28)[0]
        at += 56
        name()
        for _ in range(word()):
            definitions.add(name())
            at += 6
        at += code_size + data_size
        for _ in range(word()):
            symbol = name()
            count = word()
            if count:
                references.add(symbol)
            at += count * 6
        count = word()
        at += count * 6
        if word():
            raise ValueError("common blocks are unsupported in private symbol inventory")
        if at > len(data):
            raise ValueError("truncated private ROF")
    return definitions, references


#--------------------------------------------------------------------------------------------------
# Function:    missing_symbols
# Description: List referenced symbols that no ROF defines; __offset_<name> counts
#              as defined if <name> is.
# Parameter:   bytes data                              ROF data
# Return:      list                                    sorted symbol names
#--------------------------------------------------------------------------------------------------
def missing_symbols(data):
    definitions, references = private_symbols(data)
    return sorted(symbol for symbol in references
                  if symbol not in definitions and
                  not (symbol.startswith("__offset_") and symbol[9:] in definitions))


#--------------------------------------------------------------------------------------------------
# Function:    main
# Description: Compile each source, link it with the CLib candidate and write the
#              summary tables.
# Parameter:   void                                    no parameter
# Return:      int                                     0 if all objects built and linked, else 1
#--------------------------------------------------------------------------------------------------
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--only", help="Build source/directory paths containing this text")
    parser.add_argument("--sdk", type=Path, help="Optional Q9SDK root path")
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    objects, links, inventory, unresolved = [], [], [], []
    for directory, source in sources():
        group = directory.relative_to(ROOT)
        if source is None:
            inventory.append((str(group), "source-unavailable", "no C source in this checkout"))
            continue
        rel = source.relative_to(ROOT)
        inventory.append((str(group), "source", str(rel)))
        if args.only and args.only not in str(rel):
            continue
        # Each translation unit has its own output, including RPC client/server pairs.
        stem = group / source.stem
        target = OUT / stem.with_suffix(".r")
        log = OUT / stem.with_suffix(".log")
        target.parent.mkdir(parents=True, exist_ok=True)
        tmp = OUT / "tmp" / stem
        command = [str(QCC_RUN / "build/qcc"), "--target", "Q9-x86", "-c",
                   "--tmpdir", str(tmp), "-o", str(target), str(source)]
        target.unlink(missing_ok=True)
        with log.open("w") as file:
            result = subprocess.run(command, cwd=QCC_RUN, stdout=file, stderr=subprocess.STDOUT)
        if result.returncode:
            detail = log.read_text().splitlines()
            objects.append(("blocked", str(rel), detail[-1] if detail else "compiler failed"))
            continue
        objects.append(("built", str(rel), str(target.relative_to(OUT))))
        if not CLIB.is_file():
            links.append(("blocked", str(rel), "build the CLib runtime candidate first"))
            continue
        bundle = OUT / stem.with_suffix(".link.r")
        combined = target.read_bytes() + CLIB.read_bytes()
        bundle.write_bytes(combined)
        try:
            unresolved.extend((str(rel), symbol) for symbol in missing_symbols(combined))
        except (ValueError, IndexError, struct.error, UnicodeError) as error:
            unresolved.append((str(rel), "symbol inventory error: " + str(error)))
        linked = OUT / stem.with_suffix(".qmod")
        linked.unlink(missing_ok=True)
        result = subprocess.run([str(QLX), "--emit-prototype", str(bundle),
                                 "-O=" + str(linked)], capture_output=True, text=True)
        (OUT / stem.with_suffix(".link.log")).write_text(result.stdout + result.stderr)
        detail = (OUT / stem.with_suffix(".link.log")).read_text().splitlines()
        links.append(("blocked" if result.returncode else "linked-prototype", str(rel),
                      next((line for line in detail if "FEHLER:" in line or "ERROR" in line), detail[-1] if detail else "linker failed") if result.returncode else str(linked.relative_to(OUT))))
    suffix = "-partial" if args.only else ""
    table(OUT / "inventory.tsv", ("directory", "status", "source-or-detail"), inventory)
    table(OUT / ("summary" + suffix + ".tsv"), ("status", "source", "detail"), objects)
    table(OUT / ("link-summary" + suffix + ".tsv"), ("status", "source", "detail"), links)
    table(OUT / ("unresolved" + suffix + ".tsv"), ("source", "symbol"), unresolved)
    symbols = sorted(set(symbol for _, symbol in unresolved))
    table(OUT / ("missing-symbols" + suffix + ".tsv"), ("symbol", "tool-count", "sources"),
          [(symbol, sum(item == symbol for _, item in unresolved),
            "; ".join(source for source, item in unresolved if item == symbol)) for symbol in symbols])
    built = sum(row[0] == "built" for row in objects)
    linked = sum(row[0] == "linked-prototype" for row in links)
    print(f"x86: {built}/{len(objects)} objects; {linked} private diagnostic links; "
          f"{sum(row[1] == 'source-unavailable' for row in inventory)} directories without C source")
    return 0 if built == len(objects) and linked == built else 1

if __name__ == "__main__":
    raise SystemExit(main())
