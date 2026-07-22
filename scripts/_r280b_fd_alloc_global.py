#!/usr/bin/env python3
from pathlib import Path
es=Path("src/kernel/efi_syscalls.c")
s=es.read_text(encoding="utf-8",errors="replace")
old="static int efi_fd_alloc(void){ int i=-1; for(int s=0;s<3;s++)if(g_stdio_closed&(1<<s)){ g_stdio_closed&=~(1<<s); i=s; break; } if(i<0){ for(int k=3;k<EFI_NFD;k++)if(!g_files[k].used){ i=k; break; } } if(i<0)return -24;"
if old not in s:
 i=s.find("static int efi_fd_alloc")
 print(repr(s[i:i+250]))
 raise SystemExit(1)
new=(
"static int efi_fd_slot_busy_any(int k){ if(k<0||k>=EFI_NFD)return 1; if(g_files[k].used)return 1; "
"for(int g=0;g<FDTAB_NCTX;g++){ if(!g_fdsave_valid[g])continue; efi_file_t* e=&g_fdsave[g][k]; "
"if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_R||e->kind==FK_PIPE_W||e->kind==FK_SOCKET))return 1; } return 0; } "
"static int efi_fd_alloc(void){ int i=-1; for(int s=0;s<3;s++)if(g_stdio_closed&(1<<s)){ g_stdio_closed&=~(1<<s); i=s; break; } "
"if(i<0){ for(int k=3;k<EFI_NFD;k++)if(!efi_fd_slot_busy_any(k)){ i=k; break; } } if(i<0)return -24;"
)
s=s.replace(old,new,1)
# Also: WR-FDGRP-RECOVER must NOT recover a write to an fd that was just intended as closed reply pipe
# Prefer: if current tid has no group with this fd as UNIX, fail rather than use g0 PIPE_W
# Tighten WR recover to only FK_UNIX (not PIPE_W) for wine request path
old2="if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_W||e->kind==FK_SOCKET)){ found=gi; break; }"
# only first occurrence in write recover - replace_all might hit too much
count=s.count(old2)
print("unix-or-pipe matches", count)
# replace only in WR-FDGRP-RECOVER region
i=s.find("WR-FDGRP-RECOVER")
if i>0:
 # search backward for the if(e->used pattern near recover
 j=s.rfind("if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_W||e->kind==FK_SOCKET))", 0, i)
 if j>0:
  s=s[:j]+"if(e->used&&e->kind==FK_UNIX){ found=gi; break; }"+s[j+len("if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_W||e->kind==FK_SOCKET)){ found=gi; break; }"):]
  print("WR recover UNIX-only")
es.write_text(s,encoding="utf-8")
print("r280b: global fd slot busy across fdtabs")
