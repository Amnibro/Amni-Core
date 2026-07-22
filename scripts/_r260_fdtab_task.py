#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
if "amni_linux_cur_idx" not in s:
 old="int amni_linux_exited(void){ return g_lx_exited; }"
 new="int amni_linux_exited(void){ return g_lx_exited; }\nint amni_linux_cur_idx(void){ return g_lx_cur_idx; }"
 if old not in s: raise SystemExit("exited marker missing")
 s=s.replace(old,new,1)
old2="extern void amni_efi_fdtab_switch(uint64_t); amni_efi_fdtab_switch(cr3s&0x000FFFFFFFFFF000ull);"
new2="extern void amni_efi_fdtab_switch(uint64_t,int); extern int amni_linux_cur_idx(void); amni_efi_fdtab_switch(cr3s&0x000FFFFFFFFFF000ull, amni_linux_cur_idx());"
if old2 not in s:
 i=s.find("amni_efi_fdtab_switch")
 raise SystemExit("call site missing: "+repr(s[i:i+100] if i>=0 else None))
s=s.replace(old2,new2,1)
lp.write_text(s,encoding="utf-8",newline="\n")
print("linuxabi ok")
ep=Path("src/kernel/efi_syscalls.c")
e=ep.read_text(encoding="utf-8",errors="replace")
if "g_fdgrp_idx" not in e:
 e=e.replace("static uint64_t g_fdgrp_cr3[FDTAB_NCTX]; static int g_cur_fdgrp=0;",
             "static uint64_t g_fdgrp_cr3[FDTAB_NCTX]; static int g_fdgrp_idx[FDTAB_NCTX]; static int g_cur_fdgrp=0;",1)
old_sw="void amni_efi_fdtab_switch(uint64_t cr3){ if(!cr3)return; if(g_cur_fdgrp==0&&g_fdgrp_cr3[0]==0){ g_fdgrp_cr3[0]=cr3; g_fdsave_valid[0]=1; return; } int g=fdgrp_find(cr3);"
if old_sw not in e:
 i=e.find("void amni_efi_fdtab_switch")
 raise SystemExit("switch missing: "+repr(e[i:i+180] if i>=0 else None))
new_sw=(
"void amni_efi_fdtab_switch(uint64_t cr3,int tidx){ if(!cr3)return; "
"if(g_cur_fdgrp==0&&g_fdgrp_cr3[0]==0){ g_fdgrp_cr3[0]=cr3; g_fdgrp_idx[0]=tidx; g_fdsave_valid[0]=1; return; } "
"int g=-1; for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3&&g_fdgrp_idx[i]==tidx){g=i;break;} "
)
e=e.replace(old_sw,new_sw,1)
if "g_fdgrp_cr3[g]=cr3; amni_efi_fdtab_fork(g);" in e:
 e=e.replace("g_fdgrp_cr3[g]=cr3; amni_efi_fdtab_fork(g);","g_fdgrp_cr3[g]=cr3; g_fdgrp_idx[g]=tidx; amni_efi_fdtab_fork(g);",1)
else:
 raise SystemExit("fork assign missing")
ep.write_text(e,encoding="utf-8",newline="\n")
print("efi_syscalls ok")
# ensure ACCEPT-DROP is gone
assert "ACCEPT-DROP-CLIENT" not in e
print("verified no DROP")
