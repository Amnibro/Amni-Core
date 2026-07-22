#!/usr/bin/env python3
from pathlib import Path
ep=Path("src/kernel/efi_syscalls.c")
es=ep.read_text(encoding="utf-8",errors="replace")
# 1) Remove CONNECT-FORCE-TID block (causes NEW group mid-connect)
i=es.find("[CONNECT-FORCE-TID tid=")
if i>=0:
 j=es.rfind("{ uint64_t cr3c;", 0, i)
 k=es.find("if(g_unixln[s].qn>=4)", i)
 if j>=0 and k>=0:
  es=es[:j]+es[k:]
  print("removed CONNECT-FORCE-TID")
 else:
  print("bounds", j, k)
else:
 print("no CONNECT-FORCE marker")
# 2) Bootstrap always main key=1
old="if(g_fdgrp_cr3[0]==0){ g_fdgrp_cr3[0]=cr3; g_fdgrp_idx[0]=(tidx>0?tidx:1); g_fdsave_valid[0]=1; amni_efi_fdtab_save(0); g_cur_fdgrp=0; if(tidx==0||tidx==g_fdgrp_idx[0])return; }"
new="if(g_fdgrp_cr3[0]==0){ g_fdgrp_cr3[0]=cr3; g_fdgrp_idx[0]=1; g_fdsave_valid[0]=1; amni_efi_fdtab_save(0); g_cur_fdgrp=0; if(tidx==0||tidx==1)return; }"
if old not in es:
 i=es.find("if(g_fdgrp_cr3[0]==0)")
 print(repr(es[i:i+220]))
else:
 es=es.replace(old,new,1)
 print("bootstrap always main=1")
# 3) Keep PEER-REHOME and FORK-FROM-0 and pumps
ep.write_text(es,encoding="utf-8",newline="\n")
print("FORCE gone", "CONNECT-FORCE-TID" not in es)
print("REHOME", "PEER-REHOME-G0" in es)
print("FORK", "FORK-FROM-0" in es)
print("brace", es.count("{")-es.count("}"))
# verify linuxabi still has main-safe tid and epoll x8
ls=Path("src/kernel/linuxabi.c").read_text(encoding="utf-8",errors="replace")
print("tid main-safe", "if(!g_lx_clone_cur)return 1;" in ls)
print("epoll x8", "pz<8" in ls)
