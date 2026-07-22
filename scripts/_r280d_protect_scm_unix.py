#!/usr/bin/env python3
from pathlib import Path
es=Path("src/kernel/efi_syscalls.c")
s=es.read_text(encoding="utf-8",errors="replace")
old="if(e->used&&e->kind==FK_UNIX&&e->ux_role!=0)return 1;"
new="if(e->used&&e->kind==FK_UNIX)return 1;"
if old not in s: raise SystemExit("busy check not found")
s=s.replace(old,new,1)
old2="g_files[nf].kind=kind; g_files[nf].pipe_idx=pidx; g_files[nf].evcount=evc; g_files[nf].cloexec=0;"
if old2 not in s: raise SystemExit("scm materialize not found")
s=s.replace(old2,"g_files[nf].kind=kind; g_files[nf].pipe_idx=pidx; g_files[nf].evcount=evc; g_files[nf].cloexec=0; if(kind==FK_UNIX)g_files[nf].ux_role=4;",1)
es.write_text(s,encoding="utf-8")
print("r280d: protect all UNIX slots; SCM unix ux_role=4")
