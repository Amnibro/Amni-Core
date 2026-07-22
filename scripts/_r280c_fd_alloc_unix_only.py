#!/usr/bin/env python3
from pathlib import Path
es=Path("src/kernel/efi_syscalls.c")
s=es.read_text(encoding="utf-8",errors="replace")
old=(
"static int efi_fd_slot_busy_any(int k){ if(k<0||k>=EFI_NFD)return 1; if(g_files[k].used)return 1; "
"for(int g=0;g<FDTAB_NCTX;g++){ if(!g_fdsave_valid[g])continue; efi_file_t* e=&g_fdsave[g][k]; "
"if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_R||e->kind==FK_PIPE_W||e->kind==FK_SOCKET))return 1; } return 0; }"
)
if old not in s:
 i=s.find("efi_fd_slot_busy_any")
 print(repr(s[i:i+300]) if i>=0 else "none")
 raise SystemExit(1)
new=(
"static int efi_fd_slot_busy_any(int k){ if(k<0||k>=EFI_NFD)return 1; if(g_files[k].used)return 1; "
"for(int g=0;g<FDTAB_NCTX;g++){ if(!g_fdsave_valid[g])continue; efi_file_t* e=&g_fdsave[g][k]; "
"if(e->used&&e->kind==FK_UNIX&&e->ux_role!=0)return 1; } return 0; }"
)
es.write_text(s.replace(old,new,1),encoding="utf-8")
print("r280c: only reserve live UNIX ipc slots globally")
