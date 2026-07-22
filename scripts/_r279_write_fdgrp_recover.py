#!/usr/bin/env python3
from pathlib import Path
es=Path("src/kernel/efi_syscalls.c")
s=es.read_text(encoding="utf-8",errors="replace")
# 1) CR3-MATCH: do not overwrite g_fdgrp_idx (steals parent group tid key)
old_cm=(
"if(g<0){ for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3){ g=i; g_fdgrp_idx[i]=tidx; "
"{ extern int g_wine_test; static int cm=0; if(g_wine_test&&cm++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[FDGRP-CR3-MATCH g=\"; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(g/10))); pc((char)('0'+(g%10))); "
"const char* m2=\" tid=\"; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)tidx>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } break; } } "
)
if old_cm not in s:
 i=s.find("FDGRP-CR3-MATCH")
 print("cm site", repr(s[i-120:i+200]) if i>=0 else "none")
 raise SystemExit("CR3-MATCH block not found")
new_cm=(
"if(g<0){ for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3&&g_fdgrp_idx[i]==tidx){g=i;break;} }"
"if(g<0){ int best=-1,bestu=-1; for(int i=0;i<FDTAB_NCTX;i++){ if(!g_fdsave_valid[i]||g_fdgrp_cr3[i]!=cr3)continue; int nu=0; "
"for(int f=0;f<EFI_NFD;f++){ efi_file_t* e=&g_fdsave[i][f]; if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_W||e->kind==FK_PIPE_R))nu++; } "
"if(nu>bestu){bestu=nu;best=i;} } if(best>=0){ g=best; "
"{ extern int g_wine_test; static int cm=0; if(g_wine_test&&cm++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[FDGRP-CR3-BEST g=\"; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(g/10))); pc((char)('0'+(g%10))); "
"const char* m2=\" u=\"; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+((bestu/10)%10))); pc((char)('0'+(bestu%10))); pc(']'); } } } } "
)
s=s.replace(old_cm,new_cm,1)
# 2) write recovery: if fd not used in current grp, search saved groups for writeable fd
old_wr=(
"if (fd != 1 && fd != 2){ "
"{ extern int g_wine_test; static int wz=0; if(g_wine_test&&wz++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[WR0-FALL fd=\"; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
"const char* m2=\" used=\"; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+((fd>=0&&fd<EFI_NFD&&g_files[fd].used)?1:0))); "
"const char* m3=\" kind=\"; for(int z=0;m3[z];z++)pc(m3[z]); if(fd>=0&&fd<EFI_NFD){int k=g_files[fd].kind; pc((char)('0'+((k/10)%10))); pc((char)('0'+(k%10)));} "
"const char* m4=\" grp=\"; for(int z=0;m4[z];z++)pc(m4[z]); pc((char)('0'+(g_cur_fdgrp/10))); pc((char)('0'+(g_cur_fdgrp%10))); pc(']'); } } "
"return (int64_t)-9; }"
)
if old_wr not in s:
 i=s.find("WR0-FALL")
 print(repr(s[i-50:i+400]) if i>=0 else "none")
 raise SystemExit("WR0 block not found")
new_wr=(
"if (fd != 1 && fd != 2){ "
"if(fd>=0&&fd<EFI_NFD&&!g_files[fd].used){ int found=-1; for(int gi=0;gi<FDTAB_NCTX;gi++){ if(!g_fdsave_valid[gi]||gi==g_cur_fdgrp)continue; "
"efi_file_t* e=&g_fdsave[gi][fd]; if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_W||e->kind==FK_SOCKET)){ found=gi; break; } } "
"if(found>=0){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(found); g_cur_fdgrp=found; "
"{ extern int g_wine_test; static int wr=0; if(g_wine_test&&wr++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[WR-FDGRP-RECOVER fd=\"; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
"const char* m2=\" g=\"; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+(found/10))); pc((char)('0'+(found%10))); pc(']'); } } "
"return efi_sys_write(fd,buf,len); } } "
"{ extern int g_wine_test; static int wz=0; if(g_wine_test&&wz++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[WR0-FALL fd=\"; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
"const char* m2=\" used=\"; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+((fd>=0&&fd<EFI_NFD&&g_files[fd].used)?1:0))); "
"const char* m3=\" kind=\"; for(int z=0;m3[z];z++)pc(m3[z]); if(fd>=0&&fd<EFI_NFD){int k=g_files[fd].kind; pc((char)('0'+((k/10)%10))); pc((char)('0'+(k%10)));} "
"const char* m4=\" grp=\"; for(int z=0;m4[z];z++)pc(m4[z]); pc((char)('0'+(g_cur_fdgrp/10))); pc((char)('0'+(g_cur_fdgrp%10))); pc(']'); } } "
"return (int64_t)-9; }"
)
s=s.replace(old_wr,new_wr,1)
# recursive efi_sys_write - need forward decl or the function is already being defined. Calling self by name works in C for recursive after declaration. efi_sys_write is the function we're inside - OK in C.
es.write_text(s,encoding="utf-8")
print("r279: CR3-BEST by unix-fd count; WR-FDGRP-RECOVER on missing fd")
