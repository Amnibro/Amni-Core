#!/usr/bin/env python3
from pathlib import Path
def must(cond,msg):
 if not cond: raise SystemExit(msg)
abi=Path("src/kernel/linuxabi.c")
efi=Path("src/kernel/efi_syscalls.c")
main=Path("src/kernel/efi_main.c")
s=abi.read_text(encoding="utf-8",errors="replace")
old_gate="{ extern int g_wine_test,g_lx_spawned_wine; if(g_wine_test&&(g_lx_spawned_wine||amni_linux_in_cowfork_child())){ uint64_t cr3s; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(cr3s)); extern void amni_efi_fdtab_switch(uint64_t,int); extern int amni_linux_cur_tid(void); amni_efi_fdtab_switch(cr3s&0x000FFFFFFFFFF000ull, amni_linux_cur_tid()); } }"
new_gate="{ extern int g_wine_test; if(g_wine_test){ uint64_t cr3s; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(cr3s)); extern void amni_efi_fdtab_switch(uint64_t,int); extern int amni_linux_cur_tid(void); amni_efi_fdtab_switch(cr3s&0x000FFFFFFFFFF000ull, amni_linux_cur_tid()); } }"
if old_gate in s:
 s=s.replace(old_gate,new_gate,1)
 print("linuxabi: gate broadened")
else:
 print("linuxabi: gate already new")
rest_line="g_lx_clone_cur=prev; g_lx_clone_ctid=pc; g_lx_clone_clear=pcl; g_lx_cur_idx=pcur;"
if "amni_efi_fdtab_restore(pfdg)" not in s:
 must(rest_line in s,"lx_run_one restore missing")
 s=s.replace(rest_line,rest_line+" { extern void amni_efi_fdtab_restore(int); amni_efi_fdtab_restore(pfdg); }",1)
 decl="amni_jmpbuf_t myjmp; amni_jmpbuf_t* prev=g_lx_clone_cur; uint64_t pc=g_lx_clone_ctid; int pcl=g_lx_clone_clear; int pcur=g_lx_cur_idx;"
 must(decl in s,"lx_run_one decl missing")
 s=s.replace(decl,decl+" int pfdg; { extern int amni_efi_fdtab_cur(void); pfdg=amni_efi_fdtab_cur(); }",1)
 print("linuxabi: lx_run_one restore")
else:
 print("linuxabi: restore already present")
abi.write_text(s,encoding="utf-8",newline="\n")
e=efi.read_text(encoding="utf-8",errors="replace")
if "int amni_efi_fdtab_cur(void)" not in e:
 anchor="void amni_efi_fdtab_switch(uint64_t cr3,int tidx){"
 must(anchor in e,"switch missing")
 helpers=("int amni_efi_fdtab_cur(void){ return g_cur_fdgrp; }\n"
 "void amni_efi_fdtab_restore(int g){ if(g<0||g>=FDTAB_NCTX||!g_fdsave_valid[g]||g==g_cur_fdgrp)return; amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(g); g_cur_fdgrp=g; }\n")
 e=e.replace(anchor,helpers+anchor,1)
 print("efi: helpers")
else:
 print("efi: helpers already")
old_fork="if(g_fdsave_valid[0]&&g_cur_fdgrp!=0){ amni_efi_fdtab_load(0); amni_efi_fdtab_fork(g);"
if old_fork in e:
 e=e.replace(old_fork,"if(g_fdsave_valid[0]&&g_cur_fdgrp!=0){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(0); amni_efi_fdtab_fork(g);",1)
 print("efi: fork save")
else:
 print("efi: fork save already or missing", old_fork[:40] in e)
old_deq="for(int q=1;q<g_unixln[s].qn;q++){ g_unixln[s].q_c2s[q-1]=g_unixln[s].q_c2s[q]; g_unixln[s].q_s2c[q-1]=g_unixln[s].q_s2c[q]; } g_unixln[s].qn--;"
if old_deq in e:
 e=e.replace(old_deq,"int cgrp0=g_unixln[s].q_cgrp[0]; for(int q=1;q<g_unixln[s].qn;q++){ g_unixln[s].q_c2s[q-1]=g_unixln[s].q_c2s[q]; g_unixln[s].q_s2c[q-1]=g_unixln[s].q_s2c[q]; g_unixln[s].q_cgrp[q-1]=g_unixln[s].q_cgrp[q]; } g_unixln[s].qn--;",1)
 if "int cgrp=g_unixln[s].q_cgrp[0];" in e:
  e=e.replace("int cgrp=g_unixln[s].q_cgrp[0];","int cgrp=cgrp0;",1)
 print("efi: q_cgrp shift")
else:
 print("efi: q_cgrp already")
conn_mark="g_unixln[s].q_cgrp[q]=g_cur_fdgrp;"
if "CONNECT-GRP" not in e and conn_mark in e:
 conn_log=(
 "g_unixln[s].q_cgrp[q]=g_cur_fdgrp; "
 "{ extern int g_wine_test; static int cg=0; if(g_wine_test&&cg++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
 "void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[CONNECT-GRP g=\"; for(int z=0;m[z];z++)pc(m[z]); "
 "pc((char)('0'+((g_cur_fdgrp/10)%10))); pc((char)('0'+(g_cur_fdgrp%10))); pc(']'); } } "
 "amni_efi_fdtab_save(g_cur_fdgrp);"
 )
 e=e.replace(conn_mark,conn_log,1)
 print("efi: CONNECT-GRP")
else:
 print("efi: CONNECT-GRP already")
acc_start="static int64_t efi_sys_accept(int fd){ int s=-1;"
if acc_start in e:
 e=e.replace(acc_start,"static int64_t efi_sys_accept(int fd){ int prev_grp=g_cur_fdgrp; int s=-1;",1)
 print("efi: accept prev_grp")
if "prev_grp!=g_cur_fdgrp" not in e:
 acc_end_pat="[ACCEPT-END fd="
 must(acc_end_pat in e,"no ACCEPT-END")
 idx=e.find(acc_end_pat)
 sub=e[idx:idx+1200]
 old_ret=None
 for cand in ("return (int64_t)nf;","return nf;"):
  if cand in sub:
   old_ret=cand
   break
 must(old_ret is not None,"accept return not found: "+repr(sub[-200:]))
 pos=sub.find(old_ret)
 restore=("if(prev_grp!=g_cur_fdgrp&&prev_grp>=0&&prev_grp<FDTAB_NCTX&&g_fdsave_valid[prev_grp]){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(prev_grp); g_cur_fdgrp=prev_grp; } ")
 e=e[:idx+pos]+restore+old_ret+e[idx+pos+len(old_ret):]
 print("efi: accept restore")
else:
 print("efi: accept restore already")
efi.write_text(e,encoding="utf-8",newline="\n")
print("efi_syscalls written")
m=main.read_text(encoding="utf-8",errors="replace")
if "SPAWNED-WINE wine64" not in m:
 old_pl="{extern int g_lx_spawned_wine;const char* pl=\"/usr/bin/wine64-preloader\";int pm=1;for(int i=0;;i++){if(pl[i]!=path[i]){pm=0;break;}if(!pl[i])break;}if(pm){g_lx_spawned_wine=1;if(argv&&argv[1]&&argv[1][0]=='/'){ser_puts(\"\\n[SKIP-PRELOADER -> \");ser_puts(argv[1]);ser_puts(\"]\\n\");path=argv[1];argv=argv+1;}else ser_puts(\"\\n[SPAWNED-WINE on]\\n\");}}"
 must(old_pl in m,"preloader spawn gate missing")
 new_pl=("{extern int g_lx_spawned_wine;const char* pl=\"/usr/bin/wine64-preloader\";int pm=1;for(int i=0;;i++){if(pl[i]!=path[i]){pm=0;break;}if(!pl[i])break;}"
 "const char* w64=\"/usr/bin/wine64\";int w64m=1;for(int i=0;;i++){if(w64[i]!=path[i]){w64m=0;break;}if(!w64[i])break;}"
 "const char* w32=\"/usr/bin/wine\";int w32m=1;for(int i=0;;i++){if(w32[i]!=path[i]){w32m=0;break;}if(!w32[i])break;}"
 "if(pm||w64m||w32m){g_lx_spawned_wine=1;if(pm&&argv&&argv[1]&&argv[1][0]=='/'){ser_puts(\"\\n[SKIP-PRELOADER -> \");ser_puts(argv[1]);ser_puts(\"]\\n\");path=argv[1];argv=argv+1;}else if(pm)ser_puts(\"\\n[SPAWNED-WINE on]\\n\");else ser_puts(\"\\n[SPAWNED-WINE wine64]\\n\");}}")
 m=m.replace(old_pl,new_pl,1)
 main.write_text(m,encoding="utf-8",newline="\n")
 print("efi_main: spawn on wine64/wine paths")
else:
 print("efi_main: already")
s2=abi.read_text(encoding="utf-8",errors="replace")
e2=efi.read_text(encoding="utf-8",errors="replace")
m2=main.read_text(encoding="utf-8",errors="replace")
print("brace abi",s2.count("{")-s2.count("}"))
print("brace efi",e2.count("{")-e2.count("}"))
print("brace main",m2.count("{")-m2.count("}"))
print("checks",
 "amni_efi_fdtab_restore" in e2,
 "amni_efi_fdtab_cur" in e2,
 "pfdg" in s2,
 "CONNECT-GRP" in e2,
 "cgrp0" in e2,
 "SPAWNED-WINE wine64" in m2,
 "if(g_wine_test){ uint64_t cr3s" in s2)
