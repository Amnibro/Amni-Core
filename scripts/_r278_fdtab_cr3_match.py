#!/usr/bin/env python3
from pathlib import Path
es=Path("src/kernel/efi_syscalls.c")
s=es.read_text(encoding="utf-8",errors="replace")
old=(
"void amni_efi_fdtab_switch(uint64_t cr3,int tidx){ if(!cr3)return; if(tidx<0)tidx=0; "
"if(g_fdgrp_cr3[0]==0){ g_fdgrp_cr3[0]=cr3; g_fdgrp_idx[0]=1; g_fdsave_valid[0]=1; amni_efi_fdtab_save(0); g_cur_fdgrp=0; if(tidx==0||tidx==1)return; } "
"int g=-1; for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3&&g_fdgrp_idx[i]==tidx){g=i;break;} if(g<0){"
)
if old not in s:
 i=s.find("void amni_efi_fdtab_switch(uint64_t cr3,int tidx){")
 print(repr(s[i:i+200]) if i>=0 else "missing")
 raise SystemExit(1)
new=(
"void amni_efi_fdtab_switch(uint64_t cr3,int tidx){ if(!cr3)return; if(tidx<0)tidx=0; "
"if(g_fdgrp_cr3[0]==0){ g_fdgrp_cr3[0]=cr3; g_fdgrp_idx[0]=1; g_fdsave_valid[0]=1; amni_efi_fdtab_save(0); g_cur_fdgrp=0; if(tidx==0||tidx==1)return; } "
"int g=-1; for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3&&g_fdgrp_idx[i]==tidx){g=i;break;} "
"if(g<0){ for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3){ g=i; g_fdgrp_idx[i]=tidx; "
"{ extern int g_wine_test; static int cm=0; if(g_wine_test&&cm++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[FDGRP-CR3-MATCH g=\"; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(g/10))); pc((char)('0'+(g%10))); "
"const char* m2=\" tid=\"; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)tidx>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } break; } } "
"if(g<0){"
)
s=s.replace(old,new,1)
old2="if (fd != 1 && fd != 2) return 0;"
if old2 not in s: raise SystemExit("write fallthrough not found")
new2=(
"if (fd != 1 && fd != 2){ "
"{ extern int g_wine_test; static int wz=0; if(g_wine_test&&wz++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[WR0-FALL fd=\"; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
"const char* m2=\" used=\"; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+((fd>=0&&fd<EFI_NFD&&g_files[fd].used)?1:0))); "
"const char* m3=\" kind=\"; for(int z=0;m3[z];z++)pc(m3[z]); if(fd>=0&&fd<EFI_NFD){int k=g_files[fd].kind; pc((char)('0'+((k/10)%10))); pc((char)('0'+(k%10)));} "
"const char* m4=\" grp=\"; for(int z=0;m4[z];z++)pc(m4[z]); pc((char)('0'+(g_cur_fdgrp/10))); pc((char)('0'+(g_cur_fdgrp%10))); pc(']'); } } "
"return (int64_t)-9; }"
)
s=s.replace(old2,new2,1)
es.write_text(s,encoding="utf-8")
print("r278: fdtab CR3-only match + WR0-FALL -> -EBADF")
