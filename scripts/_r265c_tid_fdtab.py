#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
ls=lp.read_text(encoding="utf-8",errors="replace")
if "amni_linux_cur_tid" not in ls:
 old="int amni_linux_cur_idx(void){ return g_lx_cur_idx; }"
 new=("int amni_linux_cur_idx(void){ return g_lx_cur_idx; }\n"
      "int amni_linux_cur_tid(void){ if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)return (int)g_lx_pend[g_lx_cur_idx].tid; return 1; }")
 if old not in ls: raise SystemExit("cur_idx missing")
 ls=ls.replace(old,new,1)
 olds="extern int amni_linux_cur_idx(void); amni_efi_fdtab_switch(cr3s&0x000FFFFFFFFFF000ull, amni_linux_cur_idx());"
 news="extern int amni_linux_cur_tid(void); amni_efi_fdtab_switch(cr3s&0x000FFFFFFFFFF000ull, amni_linux_cur_tid());"
 if olds not in ls: raise SystemExit("switch call missing")
 ls=ls.replace(olds,news,1)
 oldr="amni_efi_fdtab_release(cr3x&0x000FFFFFFFFFF000ull,ci);"
 newr="amni_efi_fdtab_release(cr3x&0x000FFFFFFFFFF000ull,(int)g_lx_pend[ci].tid);"
 n=ls.count(oldr)
 ls=ls.replace(oldr,newr)
 print("linuxabi tid ok, release replaced", n)
 lp.write_text(ls,encoding="utf-8",newline="\n")
else:
 print("linuxabi already tid")
ep=Path("src/kernel/efi_syscalls.c")
es=ep.read_text(encoding="utf-8",errors="replace")
es=es.replace(
"void amni_efi_fdtab_switch(uint64_t cr3,int tidx){ if(!cr3)return; tidx=(tidx<0)?0:(tidx+1);",
"void amni_efi_fdtab_switch(uint64_t cr3,int tidx){ if(!cr3)return; if(tidx<0)tidx=0;",1)
es=es.replace(
"void amni_efi_fdtab_release(uint64_t cr3,int tidx){ if(!cr3)return; tidx=(tidx<0)?0:(tidx+1);",
"void amni_efi_fdtab_release(uint64_t cr3,int tidx){ if(!cr3)return; if(tidx<0)tidx=0;",1)
# remove CONNECT-OFF-SERVER block
i=es.find("[CONNECT-OFF-SERVER to=0]")
if i>=0:
 # find start of if(g_unixln[s].lgrp==g_cur_fdgrp
 j=es.rfind("if(g_unixln[s].lgrp==g_cur_fdgrp", 0, i)
 k=es.find("int c2s,s2c;", i)
 if j>=0 and k>=0:
  es=es[:j]+es[k:]
  print("removed CONNECT-OFF-SERVER block")
 else:
  print("CONNECT-OFF bounds", j, k)
else:
 print("no CONNECT-OFF marker")
ep.write_text(es,encoding="utf-8",newline="\n")
print("FORK-FROM-0 kept", "FORK-FROM-0" in es)
print("brace", es.count("{")-es.count("}"))
