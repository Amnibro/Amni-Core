#!/usr/bin/env python3
from pathlib import Path
# 1) linuxabi: cur_tid main-safe + epoll pump harder
lp=Path("src/kernel/linuxabi.c")
ls=lp.read_text(encoding="utf-8",errors="replace")
old_tid="int amni_linux_cur_tid(void){ if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)return (int)g_lx_pend[g_lx_cur_idx].tid; return 1; }"
new_tid="int amni_linux_cur_tid(void){ if(!g_lx_clone_cur)return 1; if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)return (int)g_lx_pend[g_lx_cur_idx].tid; return 1; }"
if old_tid not in ls:
 if "if(!g_lx_clone_cur)return 1;" in ls:
  print("cur_tid already main-safe")
 else:
  print(repr(ls[ls.find("amni_linux_cur_tid"):ls.find("amni_linux_cur_tid")+200]))
  raise SystemExit("tid pattern")
else:
 ls=ls.replace(old_tid,new_tid,1)
 print("cur_tid main-safe")
# epoll: pump 8 times per wait iteration when on main
old_ep="for(;;){ int64_t n=g_lx_api->sys_epoll_wait((int)a0,(void*)(uintptr_t)a1,(int)a2,0); if(n!=0)return n; amni_linux_pump_threads(); if(to==0)return 0; if(to>0&&++it>(to>>1)+1)return 0; }"
new_ep="for(;;){ int64_t n=g_lx_api->sys_epoll_wait((int)a0,(void*)(uintptr_t)a1,(int)a2,0); if(n!=0)return n; for(int pz=0;pz<8;pz++)amni_linux_pump_threads(); if(to==0)return 0; if(to>0&&++it>(to>>1)+1)return 0; }"
if old_ep not in ls:
 print("WARN epoll pattern")
else:
 ls=ls.replace(old_ep,new_ep,1)
 print("epoll pump x8")
# also read/write blocking pumps
old_rd="while(rr==-11&&it++<6000){ if(g_lx_clone_cur)lx_park(); else amni_linux_pump_threads();"
new_rd="while(rr==-11&&it++<6000){ if(g_lx_clone_cur)lx_park(); else { for(int pz=0;pz<4;pz++)amni_linux_pump_threads(); }"
if old_rd in ls:
 ls=ls.replace(old_rd,new_rd,1)
 print("read pump x4")
old_wr="while(wr==-11&&wit++<6000){ if(g_lx_clone_cur)lx_park(); else amni_linux_pump_threads();"
new_wr="while(wr==-11&&wit++<6000){ if(g_lx_clone_cur)lx_park(); else { for(int pz=0;pz<4;pz++)amni_linux_pump_threads(); }"
if old_wr in ls:
 ls=ls.replace(old_wr,new_wr,1)
 print("write pump x4")
lp.write_text(ls,encoding="utf-8",newline="\n")
# 2) efi: force fdtab_switch at connect_unix entry for AF_UNIX
ep=Path("src/kernel/efi_syscalls.c")
es=ep.read_text(encoding="utf-8",errors="replace")
if "CONNECT-FORCE-TID" in es:
 print("connect force already")
else:
 # after finding listening socket s and before pipe alloc
 # insert after: if(s<0||!g_unixln[s].listening){ ... return -111; }  and before qn>=4 check or c2s
 # Find the normal connect path after CU-FAIL-A block ends, before qn>=4
 needle="if(g_unixln[s].qn>=4){ static int cd2=0;"
 if needle not in es:
  # try without space
  print("qn4", es.find("qn>=4"))
  raise SystemExit("qn>=4 missing")
 force=(
 " { uint64_t cr3c; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(cr3c)); "
 "extern int amni_linux_cur_tid(void); "
 "int ctid=amni_linux_cur_tid(); "
 "amni_efi_fdtab_switch(cr3c&0x000FFFFFFFFFF000ull,ctid); "
 "{ extern int g_wine_test; static int cft=0; if(g_wine_test&&cft++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
 "void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[CONNECT-FORCE-TID tid=\"; for(int z=0;m[z];z++)pc(m[z]); "
 "for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)ctid>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
 "const char* m2=\" grp=\"; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+((g_cur_fdgrp/10)%10))); pc((char)('0'+(g_cur_fdgrp%10))); "
 "const char* m3=\" lgrp=\"; for(int z=0;m3[z];z++)pc(m3[z]); pc((char)('0'+((g_unixln[s].lgrp/10)%10))); pc((char)('0'+(g_unixln[s].lgrp%10))); "
 "pc(']'); } } } "
 )
 es=es.replace(needle,force+needle,1)
 print("connect force tid inserted")
# ensure fdtab_switch is declared early
if "void amni_efi_fdtab_switch(uint64_t" not in es.split("efi_sys_connect_unix")[0]:
 es=es.replace(
  "void amni_efi_fdtab_save(int ctx);\nvoid amni_efi_fdtab_load(int ctx);",
  "void amni_efi_fdtab_save(int ctx);\nvoid amni_efi_fdtab_load(int ctx);\nvoid amni_efi_fdtab_switch(uint64_t cr3,int tidx);",
  1)
 print("fdtab_switch forward decl")
# 3) accept: also force switch by re-calling fdtab with cur_tid before ensure_lgrp? 
# ensure_lgrp already switches to lgrp - good for accept.
# 4) PEER-SAME: if same group, move client end to group 0 / client group by saving into g_fdsave[cgrp]
# Actually when cgrp==cur==server, client end is wrong; re-home to group 0 if server is not 0
old_peer_same=None
# find PEER-SAME-OR-X block
i=es.find("PEER-SAME-OR-X")
if i>=0:
 print("peer same at", i)
 # after log, if cgrp==cur && cur!=0, rehome client fd into group 0
 # Find the smart detach block
 old_smart=(
 " { int cgrp=g_unixln[s].q_cgrp[0]; "
 "{ extern int g_wine_test; static int pdx=0; if(g_wine_test&&pdx++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
 "void(*pc2)(char)=g_syscall_ctx->ser_putc; const char* md=\"[PEER-SAME-OR-X cli=\"; for(int z=0;md[z];z++)pc2(md[z]); "
 "for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)li>>z)&0xf);pc2((char)(d<10?'0'+d:'a'+d-10));} "
 "const char* mg=\" cgrp=\"; for(int z=0;mg[z];z++)pc2(mg[z]); pc2((char)('0'+((cgrp/10)%10))); pc2((char)('0'+(cgrp%10))); "
 "const char* mc=\" cur=\"; for(int z=0;mc[z];z++)pc2(mc[z]); pc2((char)('0'+((g_cur_fdgrp/10)%10))); pc2((char)('0'+(g_cur_fdgrp%10))); "
 "pc2((cgrp!=g_cur_fdgrp)?'X':'S'); pc2(']'); } } "
 "if(cgrp!=g_cur_fdgrp){ "
 "if(c2s>=0&&c2s<EFI_NPIPE&&g_pipes[c2s].used&&g_pipes[c2s].refs>0)g_pipes[c2s].refs--; "
 "if(s2c>=0&&s2c<EFI_NPIPE&&g_pipes[s2c].used&&g_pipes[s2c].refs>0)g_pipes[s2c].refs--; "
 "for(unsigned z=0;z<sizeof(g_files[li]);z++)((uint8_t*)&g_files[li])[z]=0; } }"
 )
 new_rehome=(
 " { int cgrp=g_unixln[s].q_cgrp[0]; "
 "{ extern int g_wine_test; static int pdx=0; if(g_wine_test&&pdx++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
 "void(*pc2)(char)=g_syscall_ctx->ser_putc; const char* md=\"[PEER-SAME-OR-X cli=\"; for(int z=0;md[z];z++)pc2(md[z]); "
 "for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)li>>z)&0xf);pc2((char)(d<10?'0'+d:'a'+d-10));} "
 "const char* mg=\" cgrp=\"; for(int z=0;mg[z];z++)pc2(mg[z]); pc2((char)('0'+((cgrp/10)%10))); pc2((char)('0'+(cgrp%10))); "
 "const char* mc=\" cur=\"; for(int z=0;mc[z];z++)pc2(mc[z]); pc2((char)('0'+((g_cur_fdgrp/10)%10))); pc2((char)('0'+(g_cur_fdgrp%10))); "
 "pc2((cgrp!=g_cur_fdgrp)?'X':'S'); pc2(']'); } } "
 "if(cgrp!=g_cur_fdgrp){ "
 "if(c2s>=0&&c2s<EFI_NPIPE&&g_pipes[c2s].used&&g_pipes[c2s].refs>0)g_pipes[c2s].refs--; "
 "if(s2c>=0&&s2c<EFI_NPIPE&&g_pipes[s2c].used&&g_pipes[s2c].refs>0)g_pipes[s2c].refs--; "
 "for(unsigned z=0;z<sizeof(g_files[li]);z++)((uint8_t*)&g_files[li])[z]=0; } "
 "else if(g_cur_fdgrp!=0&&g_fdsave_valid[0]){ "
 "/* rehome phantom client end into group 0 so server table is clean */ "
 "efi_file_t ce=g_files[li]; "
 "for(unsigned z=0;z<sizeof(g_files[li]);z++)((uint8_t*)&g_files[li])[z]=0; "
 "if(!g_fdsave[0][li].used){ g_fdsave[0][li]=ce; } "
 "else { int ni=-1; for(int k=3;k<EFI_NFD;k++)if(!g_fdsave[0][k].used){ni=k;break;} "
 "if(ni>=0)g_fdsave[0][ni]=ce; "
 "else { if(c2s>=0&&c2s<EFI_NPIPE&&g_pipes[c2s].used&&g_pipes[c2s].refs>0)g_pipes[c2s].refs--; "
 "if(s2c>=0&&s2c<EFI_NPIPE&&g_pipes[s2c].used&&g_pipes[s2c].refs>0)g_pipes[s2c].refs--; } } "
 "{ extern int g_wine_test; static int rh=0; if(g_wine_test&&rh++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
 "void(*pc2)(char)=g_syscall_ctx->ser_putc; const char* md=\"[PEER-REHOME-G0]\"; for(int z=0;md[z];z++)pc2(md[z]); } } } }"
 )
 if old_smart in es:
  es=es.replace(old_smart,new_rehome,1)
  print("PEER rehome g0 installed")
 else:
  print("WARN smart peer block mismatch")
  print("has SAME", "PEER-SAME-OR-X" in es)
ep.write_text(es,encoding="utf-8",newline="\n")
print("brace", es.count("{")-es.count("}"))
print("CONNECT-FORCE", "CONNECT-FORCE-TID" in es)
print("REHOME", "PEER-REHOME-G0" in es)
print("g_fdsave used", "g_fdsave[0]" in es)
