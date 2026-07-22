#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
if "amni_efi_fdtab_release" in s and "FDTAB_NCTX 48" in s:
 print("already applied")
 raise SystemExit(0)
if "#define FDTAB_NCTX 16" not in s:
 raise SystemExit("FDTAB_NCTX 16 missing")
s=s.replace("#define FDTAB_NCTX 16","#define FDTAB_NCTX 48",1)
# replace entire fdtab_switch with improved version
old_start="void amni_efi_fdtab_switch(uint64_t cr3,int tidx){"
i=s.find(old_start)
if i<0: raise SystemExit("switch missing")
# find end of function - matching braces from i
depth=0; j=i
started=False
while j<len(s):
 if s[j]=='{':
  depth+=1; started=True
 elif s[j]=='}':
  depth-=1
  if started and depth==0:
   j+=1
   break
 j+=1
new_fn=r'''void amni_efi_fdtab_drop(int g){ if(g<=0||g>=FDTAB_NCTX)return; for(int f=0;f<EFI_NFD;f++){ efi_file_t* e=&g_fdsave[g][f]; if(e->used){ int k=e->kind; int pi=e->pipe_idx; int pr=(int)e->evcount; if((k==FK_PIPE_R||k==FK_PIPE_W||k==FK_UNIX)&&pi>=0&&pi<EFI_NPIPE&&g_pipes[pi].used&&g_pipes[pi].refs>0){ if(--g_pipes[pi].refs<=0){ g_pipes[pi].used=0; g_pipes[pi].shutwr=0; g_pipes[pi].gen++; } } if(k==FK_UNIX&&pr>=0&&pr<EFI_NPIPE&&g_pipes[pr].used&&g_pipes[pr].refs>0){ if(--g_pipes[pr].refs<=0){ g_pipes[pr].used=0; g_pipes[pr].shutwr=0; g_pipes[pr].gen++; } } } for(unsigned z=0;z<sizeof(efi_file_t);z++)((uint8_t*)e)[z]=0; } g_fdsave_valid[g]=0; g_fdgrp_cr3[g]=0; g_fdgrp_idx[g]=-999; }
void amni_efi_fdtab_release(uint64_t cr3,int tidx){ if(!cr3)return; if(tidx<0)tidx=0; for(int i=1;i<FDTAB_NCTX;i++){ if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3&&g_fdgrp_idx[i]==tidx){ if(i==g_cur_fdgrp){ if(g_fdsave_valid[0]){ amni_efi_fdtab_save(i); amni_efi_fdtab_load(0); g_cur_fdgrp=0; } else return; } amni_efi_fdtab_drop(i); { extern int g_wine_test; static int fr=0; if(g_wine_test&&fr++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[FDGRP-RELEASE g="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(i/10))); pc((char)('0'+(i%10))); const char* m2=" tidx="; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+((tidx/10)%10))); pc((char)('0'+(tidx%10))); pc(']'); } } return; } } }
void amni_efi_fdtab_switch(uint64_t cr3,int tidx){ if(!cr3)return; if(tidx<0)tidx=0; if(g_cur_fdgrp==0&&g_fdgrp_cr3[0]==0){ g_fdgrp_cr3[0]=cr3; g_fdgrp_idx[0]=tidx; g_fdsave_valid[0]=1; return; } int g=-1; for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3&&g_fdgrp_idx[i]==tidx){g=i;break;} if(g<0){ for(int i=1;i<FDTAB_NCTX;i++)if(!g_fdsave_valid[i]){ g=i; break; } if(g<0){ for(int i=FDTAB_NCTX-1;i>=1;i--){ if(i==g_cur_fdgrp)continue; amni_efi_fdtab_drop(i); g=i; { extern int g_wine_test; static int rc=0; if(g_wine_test&&rc++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[FDGRP-RECLAIM g="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(i/10))); pc((char)('0'+(i%10))); pc(']'); } } break; } } if(g<0){ extern int g_wine_test; static int fx=0; if(g_wine_test&&fx++<5&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="\n[FDGRP-EXHAUST-HARD cur="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(g_cur_fdgrp/10))); pc((char)('0'+(g_cur_fdgrp%10))); pc(']'); } return; } amni_efi_fdtab_save(g_cur_fdgrp); g_fdgrp_cr3[g]=cr3; g_fdgrp_idx[g]=tidx; amni_efi_fdtab_fork(g); amni_efi_fdtab_load(g); g_cur_fdgrp=g; { extern int g_wine_test; static int nw=0; if(g_wine_test&&nw++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[FDGRP-NEW g="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(g/10))); pc((char)('0'+(g%10))); const char* m2=" tidx="; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+((tidx/10)%10))); pc((char)('0'+(tidx%10))); int nu=0; for(int z=0;z<FDTAB_NCTX;z++)if(g_fdsave_valid[z])nu++; const char* m3=" used="; for(int z=0;m3[z];z++)pc(m3[z]); pc((char)('0'+(nu/10))); pc((char)('0'+(nu%10))); pc(']'); } } return; } if(g!=g_cur_fdgrp){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(g); g_cur_fdgrp=g; } }
'''
s=s[:i]+new_fn+s[j:]
# init g_fdgrp_idx to allow -999 sentinel - already int
p.write_text(s,encoding="utf-8",newline="\n")
print("r263 efi_syscalls ok", "amni_efi_fdtab_release" in s, "FDTAB_NCTX 48" in s)
# linuxabi: release on forkstyle exit
lp=Path("src/kernel/linuxabi.c")
ls=lp.read_text(encoding="utf-8",errors="replace")
if "amni_efi_fdtab_release" in ls:
 print("linuxabi already hooks release")
else:
 needle="if(g_lx_cow2_live&&g_lx_clone_cur&&g_lx_cur_idx>=0&&g_lx_pend[g_lx_cur_idx].forkstyle&&g_lx_clone_cur){ int ci=g_lx_cur_idx;"
 # might be slightly different
 if "forkstyle&&g_lx_clone_cur){ int ci=g_lx_cur_idx;" in ls:
  old="forkstyle&&g_lx_clone_cur){ int ci=g_lx_cur_idx; (g_lx_zt_n<8)?"
  new=("forkstyle&&g_lx_clone_cur){ int ci=g_lx_cur_idx; "
       "{ uint64_t cr3x; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(cr3x)); "
       "extern void amni_efi_fdtab_release(uint64_t,int); "
       "amni_efi_fdtab_release(cr3x&0x000FFFFFFFFFF000ull,ci); } "
       "(g_lx_zt_n<8)?")
  if old not in ls:
   print("WARN exit needle")
  else:
   ls=ls.replace(old,new,1)
   print("exit release hooked")
 else:
  print("WARN no forkstyle exit pattern")
 # SPAWN-KILL
 oldk="if(g_lx_ser){const char* m=\"\\n[SPAWN-KILL pid=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)g_lx_pend[ci].tid); g_lx_ser(']');g_lx_ser('\\n');}"
 if oldk in ls:
  ls=ls.replace(oldk,oldk+" { uint64_t cr3x; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(cr3x)); extern void amni_efi_fdtab_release(uint64_t,int); amni_efi_fdtab_release(cr3x&0x000FFFFFFFFFF000ull,ci); }",1)
  print("spawn-kill release hooked")
 lp.write_text(ls,encoding="utf-8",newline="\n")
print("done")
