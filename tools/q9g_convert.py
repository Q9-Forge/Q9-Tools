#!/usr/bin/env python3
#--------------------------------------------------------------------------------------------------
# File:        q9g_convert.py
#
# Description: Moves the file-scope static variables of a Q9 tool into struct q9_globals
#              (include/q9_globals.h), replaces their uses by Q9G.<name> and adds an entry to the
#              edition history. The file is changed in place. Initial values are not transferred:
#              the script prints them, and they must be set by hand in the program.
#              Usage: q9g_convert.py <file.c> <storage bytes or 0> <edition text> [initials]
# Owner:       cla / afoe
# Version:     0.10
#
# This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
#
# Edition History
#---------+-----+--------------------------------------------------------------------------+------
# Date    | Ver.| Description                                                              | By
#---------+-----+--------------------------------------------------------------------------+------
# 27-01-01| 0.10| Initial version                                                          | cla
#---------+-----+--------------------------------------------------------------------------+------
import re
import sys
from datetime import date

if len(sys.argv) not in (4, 5):
    sys.exit('Usage: q9g_convert.py <file.c> <storage bytes or 0> <edition text> [initials]')
path, storage, edition = sys.argv[1], int(sys.argv[2]), sys.argv[3]
initials = sys.argv[4] if len(sys.argv) == 5 else 'cla'
src = open(path).read()
decl = re.compile(r'^static ((?:const )?[a-z0-9_ ]*?[a-z0-9_]+[ *]+)([a-z_][a-z0-9_]*)((?:\[[^]]*\])*)( *= *[^;(]*)?;(.*)$')
lines = src.split('\n')
names, members, first, inits = [], [], None, []
for i, line in enumerate(lines):
    m = decl.match(line)
    if not m or '(' in line.split('//')[0].split('=')[0]:
        continue
    typ, name, dims, init, rest = m.groups()
    if 'const' in typ and '*' not in typ:
        continue                                   # read-only tables stay
    names.append(name)
    members.append(f'    {typ.strip()}{" " if not typ.endswith("*") else ""}{name}{dims};{rest}')
    if init:
        inits.append((name, init.split('=', 1)[1].strip()))
    if first is None:
        first = i
    lines[i] = None
if not names:
    sys.exit(f'{path}: no static variables')
block = ['#include "../../include/q9_globals.h"', '']
if storage:
    block[0:0] = [f'#define Q9_TOOL_STORAGE_SIZE {storage}   // globals of this tool (module data: + 256)']
block += ['struct q9_globals {'] + members + ['};', 'Q9_GLOBALS_DEFINE;']
lines[first] = '\n'.join(block)
body = '\n'.join(l for l in lines if l is not None)
head, tail = body.split('Q9_GLOBALS_DEFINE;', 1)
for name in names:
    pattern = re.compile(r'(?<![\w.>])(?<!struct )' + re.escape(name) + r'(?!\w)')
    out = []
    for line in tail.split('\n'):
        code, sep, comment = line.partition('//')
        out.append(pattern.sub('Q9G.' + name, code) + sep + comment)
    tail = '\n'.join(out)
body = head + 'Q9G_GLOBALS_MARK' + tail
body = body.replace('Q9G_GLOBALS_MARK', 'Q9_GLOBALS_DEFINE;')
# edition history and version
vm = re.search(r'^// Version: +(\d+)\.(\d+)', body, re.M)
if vm:
    new = f'{vm.group(1)}.{int(vm.group(2)) + 1:02d}'
    body = body.replace(vm.group(0), vm.group(0)[:-len(vm.group(1) + "." + vm.group(2))] + new, 1)
    hist = [m for m in re.finditer(r'^// \d\d-\d\d-\d\d\|[^\n]*\n(?://  +\|[^\n]*\n)*', body, re.M)]
    if hist:
        at = hist[-1].end()
        body = body[:at] + f'// {date.today():%y-%m-%d}| {new}| {edition:<73}| {initials}\n' + body[at:]
open(path, 'w').write(body)
print(path, 'globals:', ' '.join(names), 'init:', inits)
