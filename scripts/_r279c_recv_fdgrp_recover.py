#!/usr/bin/env python3
from pathlib import Path
es=Path("src/kernel/efi_syscalls.c")
s=es.read_text(encoding="utf-8",errors="replace")
# helper snippet for fdgrp recover - inject before recvfrom early return
old="static int64_t efi_sys_recvfrom(int fd, void* buf, uint64_t len, void* addr){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used||!buf)return -88;"
if old not in s:
 i=s.find("static int64_t efi_sys_recvfrom")
 print(repr(s[i:i+200]) if i>=0 else "none")
 raise SystemExit("recvfrom not found")
new=(
"static int64_t efi_sys_recvfrom(int fd, void* buf, uint64_t len, void* addr){ "
"if(fd>=3&&fd<EFI_NFD&&!g_files[fd].used){ int found=-1,best=-1,bestk=-1; "
"for(int gi=0;gi<FDTAB_NCTX;gi++){ if(!g_fdsave_valid[gi])continue; efi_file_t* e=&g_fdsave[gi][fd]; "
"if(!e->used)continue; int k=e->kind; if(k==FK_UNIX){found=gi;break;} if(k==FK_SOCKET||k==FK_UDP){if(best<0){best=gi;bestk=k;}} } "
"if(found<0)found=best; if(found>=0){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(found); g_cur_fdgrp=found; "
"{ extern int g_wine_test; static int rr=0; if(g_wine_test&&rr++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[RD-FDGRP-RECOVER fd=\"; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
"const char* m2=\" g=\"; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+(found/10))); pc((char)('0'+(found%10))); pc(']'); } } } } "
"if(fd<3||fd>=EFI_NFD||!g_files[fd].used||!buf)return -88;"
)
s=s.replace(old,new,1)
# improve WR recover: prefer non-0 groups, skip g0 first pass
old_wr=(
"if(fd>=0&&fd<EFI_NFD&&!g_files[fd].used){ int found=-1; for(int gi=0;gi<FDTAB_NCTX;gi++){ if(!g_fdsave_valid[gi]||gi==g_cur_fdgrp)continue; "
"efi_file_t* e=&g_fdsave[gi][fd]; if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_W||e->kind==FK_SOCKET)){ found=gi; break; } } "
"if(found>=0){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(found); g_cur_fdgrp=found; "
)
if old_wr not in s:
 print("wr recover pattern missing, skip refine")
else:
 new_wr=(
"if(fd>=0&&fd<EFI_NFD&&!g_files[fd].used){ int found=-1; "
"for(int pass=0;pass<2&&found<0;pass++){ for(int gi=0;gi<FDTAB_NCTX;gi++){ if(!g_fdsave_valid[gi]||gi==g_cur_fdgrp)continue; "
"if(pass==0&&gi==0)continue; efi_file_t* e=&g_fdsave[gi][fd]; "
"if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_W||e->kind==FK_SOCKET)){ found=gi; break; } } } "
"if(found>=0){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(found); g_cur_fdgrp=found; "
 )
 s=s.replace(old_wr,new_wr,1)
 print("WR recover prefers non-g0")
es.write_text(s,encoding="utf-8")
print("r279c: RD-FDGRP-RECOVER on recvfrom")
