#!/usr/bin/env python3
from pathlib import Path
es=Path("src/kernel/efi_syscalls.c")
s=es.read_text(encoding="utf-8",errors="replace")
old="g_files[nf].kind=kind; g_files[nf].pipe_idx=pidx; g_files[nf].evcount=evc; g_files[nf].cloexec=0; if(kind==FK_UNIX)g_files[nf].ux_role=4;"
if old not in s: raise SystemExit("site missing")
new=(
"g_files[nf].kind=kind; g_files[nf].pipe_idx=pidx; g_files[nf].evcount=evc; g_files[nf].cloexec=0; "
"if(kind==FK_UNIX){ g_files[nf].ux_role=4; amni_efi_fdtab_save(g_cur_fdgrp); g_fdsave_valid[g_cur_fdgrp]=1; "
"{ extern int g_wine_test; static int ss=0; if(g_wine_test&&ss++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[SCM-PIN fd=\"; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)nf>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
"const char* m2=\" g=\"; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+(g_cur_fdgrp/10))); pc((char)('0'+(g_cur_fdgrp%10))); pc(']'); } } }"
)
es.write_text(s.replace(old,new,1),encoding="utf-8")
print("r280e: SCM-PIN fdtab_save after UNIX recv")
