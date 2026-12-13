#!/usr/bin/env python3
#--------------------------------------------------------------------------------------------------
# File:         arm64_stream_test.py
#
# Description:  Exercise ARM64 ident against concatenated module streams.
# Owner:        cla / afoe
# Version:      0.11
#
# This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
#
# Edition History
#---------+-----+--------------------------------------------------------------------------+------
# Date    | Ver.| Description                                                              | By
#---------+-----+--------------------------------------------------------------------------+------
# 26-12-05| 0.11| Add coding-rule file and function headers                                   | luc
#---------+-----+--------------------------------------------------------------------------+------
from pathlib import Path
import os, struct, subprocess, sys, tempfile
root=Path(__file__).resolve().parents[3]
data=Path(sys.argv[1]).read_bytes()
names=[];offsets=[];offset=0
while offset<len(data):
    size=struct.unpack_from('<I',data,offset+4)[0]
    name=offset+struct.unpack_from('<I',data,offset+12)[0]
    assert size>=92 and offset+size<=len(data)
    names.append(data[name:data.index(0,name)].decode());offsets.append(offset);offset+=size
assert len(names)>2 and offset==len(data)
cc=subprocess.check_output(['xcrun','--find','clang'],text=True).strip() if sys.platform=='darwin' else 'cc'
with tempfile.TemporaryDirectory() as tmp:
    out=Path(tmp);exe=out/'ident';sample=out/'q9boot'
    (out/'module.h').write_text('''#include <stdint.h>
int q9_module_open(const char *,uint64_t *,uint64_t *);
int q9_module_read(uint64_t,uint64_t,void *,uint64_t);
''')
    (out/'stub.c').write_text('''#include "module.h"
int q9_module_open(const char *p,uint64_t *i,uint64_t *s) {(void)p;(void)i;(void)s;return 1;}
int q9_module_read(uint64_t i,uint64_t o,void *p,uint64_t s) {(void)i;(void)o;(void)p;(void)s;return 1;}
''')
    env=dict(os.environ)
    if sys.platform=='darwin':env['SDKROOT']=subprocess.check_output(['xcrun','--show-sdk-path'],text=True).strip()
    subprocess.run([cc,'-std=c11','-Wall','-Wextra','-Werror','-fsanitize=address,undefined',
        '-D__Q9_NATIVE64__','-I'+str(out),str(root/'SYSTEM/ident/ident.c'),str(out/'stub.c'),'-o',str(exe)],check=True,env=env)
    #--------------------------------------------------------------------------------------------------
    # Function:     run
    # Description:  Run ident against the selected bytes and options.
    # Parameter:    content                             file contents
    #               *options                            command-line options
    # Return:       subprocess.CompletedProcess         captured command result
    #--------------------------------------------------------------------------------------------------
    def run(content,*options):
        sample.write_bytes(content)
        return subprocess.run([str(exe),*options,str(sample)],capture_output=True,text=True)
    r=run(data,'-q');assert r.returncode==0,(r.stdout,r.stderr)
    assert [line.split()[-1] for line in r.stdout.splitlines()]==names,r.stdout
    r=run(data);assert r.returncode==0 and r.stdout.count('Header for:')==len(names)
    assert r.stdout.count('\n\n')==len(names),r.stdout
    r=run(data,'-s');assert r.returncode==0 and not r.stdout
    bad=bytearray(data);bad[offsets[1]+100]^=1
    r=run(bad,'-q');assert r.returncode==1 and names[-1] in r.stdout
    r=run(bad,'-s');assert r.returncode==1 and len(r.stdout.splitlines())==1 and names[1] in r.stdout
    for bad in (b'',data[:-1],data+b'junk',data[:offsets[1]+20]):
        r=run(bad,'-q');assert r.returncode==1 and r.stderr
    bad=bytearray(data);struct.pack_into('<I',bad,offsets[1]+4,0)
    assert run(bad,'-q').returncode==1
    assert run(data[:offsets[1]],'-q').returncode==0
print(f'PASS ARM64 ident: all {len(names)} modules, single module, CRC failures, silent mode, truncation and trailing garbage')
