#!/usr/bin/env python3
from pathlib import Path
es=Path("src/kernel/efi_syscalls.c")
s=es.read_text(encoding="utf-8",errors="replace")
old=(
"void amni_efi_fdtab_switch(uint64_t cr3,int tidx){ if(!cr3)return; if(tidx<0)tidx=0; "
"if(g_fdgrp_cr3[0]==0){ g_fdgrp_cr3[0]=cr3; g_fdgrp_idx[0]=1; g_fdsave_valid[0]=1; amni_efi_fdtab_save(0); g_cur_fdgrp=0; if(tidx==0||tidx==1)return; } "
"int g=-1; for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3&&g_fdgrp_idx[i]==tidx){g=i;break;} "
"if(g<0){ for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3&&g_fdgrp_idx[i]==tidx){g=i;break;} }"
"if(g<0){ int best=-1,bestu=-1; for(int i=0;i<FDTAB_NCTX;i++){ if(!g_fdsave_valid[i]||g_fdgrp_cr3[i]!=cr3)continue; int nu=0; "
"for(int f=0;f<EFI_NFD;f++){ efi_file_t* e=&g_fdsave[i][f]; if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_W||e->kind==FK_PIPE_R))nu++; } "
"if(nu>bestu){bestu=nu;best=i;} } if(best>=0){ g=best; "
"{ extern int g_wine_test; static int cm=0; if(g_wine_test&&cm++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[FDGRP-CR3-BEST g=\"; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(g/10))); pc((char)('0'+(g%10))); "
"const char* m2=\" u=\"; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+((bestu/10)%10))); pc((char)('0'+(bestu%10))); pc(']'); } } } } "
"if(g<0){"
)
# The duplicate exact match was from my earlier edit - read actual current start of function
i=s.find("void amni_efi_fdtab_switch(uint64_t cr3,int tidx){")
if i<0: raise SystemExit("no switch")
# replace from function start through first exact-match loop and CR3-BEST block up to "if(g<0){ for(int i=1"
end=s.find("if(g<0){ for(int i=1;i<FDTAB_NCTX;i++)if(!g_fdsave_valid[i])", i)
if end<0: raise SystemExit("no new-group branch")
head=s[i:end]
print("HEAD_LEN", len(head))
print(head[:400])
new=(
"void amni_efi_fdtab_switch(uint64_t cr3,int tidx){ if(!cr3)return; if(tidx<0)tidx=0; "
"if(g_fdgrp_cr3[0]==0){ g_fdgrp_cr3[0]=cr3; g_fdgrp_idx[0]=1; g_fdsave_valid[0]=1; amni_efi_fdtab_save(0); g_cur_fdgrp=0; if(tidx==0||tidx==1)return; } "
"int g=-1; "
"if(tidx>1){ for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_idx[i]==tidx){ g=i; "
"if(g_fdgrp_cr3[i]!=cr3&&cr3)g_fdgrp_cr3[i]=cr3; "
"{ extern int g_wine_test; static int tm=0; if(g_wine_test&&tm++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[FDGRP-TID-MATCH g=\"; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(g/10))); pc((char)('0'+(g%10))); "
"const char* m2=\" tid=\"; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)tidx>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } break; } } "
"if(g<0){ for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3&&g_fdgrp_idx[i]==tidx){g=i;break;} } "
"if(g<0){ int best=-1,bestu=-1; for(int i=0;i<FDTAB_NCTX;i++){ if(!g_fdsave_valid[i]||g_fdgrp_cr3[i]!=cr3)continue; "
"if(tidx>1&&i==0)continue; int nu=0; "
"for(int f=0;f<EFI_NFD;f++){ efi_file_t* e=&g_fdsave[i][f]; if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_W||e->kind==FK_PIPE_R))nu++; } "
"if(nu>bestu){bestu=nu;best=i;} } if(best>=0){ g=best; "
"{ extern int g_wine_test; static int cm=0; if(g_wine_test&&cm++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[FDGRP-CR3-BEST g=\"; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(g/10))); pc((char)('0'+(g%10))); "
"const char* m2=\" u=\"; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+((bestu/10)%10))); pc((char)('0'+(bestu%10))); pc(']'); } } } } "
)
s=s[:i]+new+s[end:]
es.write_text(s,encoding="utf-8")
print("r279b: TID-MATCH first; CR3-BEST skips g0 for tidx>1")
