#!/usr/bin/env python3
from pathlib import Path
es=Path("src/kernel/efi_syscalls.c")
s=es.read_text(encoding="utf-8",errors="replace")
old="if(fd>=3&&fd<EFI_NFD&&!g_files[fd].used){ int found=-1,best=-1,bestk=-1;"
new="if(fd>=3&&fd<EFI_NFD&&(!g_files[fd].used||(g_files[fd].kind!=FK_UNIX&&g_files[fd].kind!=FK_SOCKET&&g_files[fd].kind!=FK_UDP))){ int found=-1,best=-1,bestk=-1;"
if old not in s: raise SystemExit("not found")
es.write_text(s.replace(old,new,1),encoding="utf-8")
print("r279d: recv recover on wrong kind too")
