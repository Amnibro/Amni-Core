#!/usr/bin/env python3
from pathlib import Path
es=Path("src/kernel/efi_syscalls.c")
s=es.read_text(encoding="utf-8",errors="replace")
# Replace RD recover block search with tid-prefer
old=(
"if(fd>=3&&fd<EFI_NFD&&(!g_files[fd].used||(g_files[fd].kind!=FK_UNIX&&g_files[fd].kind!=FK_SOCKET&&g_files[fd].kind!=FK_UDP))){ int found=-1,best=-1,bestk=-1; "
"for(int gi=0;gi<FDTAB_NCTX;gi++){ if(!g_fdsave_valid[gi])continue; efi_file_t* e=&g_fdsave[gi][fd]; "
"if(!e->used)continue; int k=e->kind; if(k==FK_UNIX){found=gi;break;} if(k==FK_SOCKET||k==FK_UDP){if(best<0){best=gi;bestk=k;}} } "
"if(found<0)found=best; if(found>=0){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(found); g_cur_fdgrp=found; "
)
if old not in s:
 i=s.find("RD-FDGRP-RECOVER")
 print(repr(s[i-300:i+100]) if i>=0 else "none")
 raise SystemExit(1)
new=(
"if(fd>=3&&fd<EFI_NFD&&(!g_files[fd].used||(g_files[fd].kind!=FK_UNIX&&g_files[fd].kind!=FK_SOCKET&&g_files[fd].kind!=FK_UDP))){ int found=-1; "
"int want_tid=0; { extern int amni_linux_cur_tid(void); want_tid=amni_linux_cur_tid(); } "
"for(int pass=0;pass<3&&found<0;pass++){ for(int gi=0;gi<FDTAB_NCTX;gi++){ if(!g_fdsave_valid[gi])continue; "
"if(pass==0&&(want_tid<=1||g_fdgrp_idx[gi]!=want_tid))continue; "
"if(pass==1&&gi==0)continue; "
"efi_file_t* e=&g_fdsave[gi][fd]; if(!e->used)continue; int k=e->kind; "
"if(k==FK_UNIX||k==FK_SOCKET||k==FK_UDP){ found=gi; break; } } } "
"if(found>=0){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(found); g_cur_fdgrp=found; "
)
s=s.replace(old,new,1)
# WR recover already prefers non-g0; add tid pass
oldw=(
"if(fd>=0&&fd<EFI_NFD&&!g_files[fd].used){ int found=-1; "
"for(int pass=0;pass<2&&found<0;pass++){ for(int gi=0;gi<FDTAB_NCTX;gi++){ if(!g_fdsave_valid[gi]||gi==g_cur_fdgrp)continue; "
"if(pass==0&&gi==0)continue; efi_file_t* e=&g_fdsave[gi][fd]; "
"if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_W||e->kind==FK_SOCKET)){ found=gi; break; } } } "
)
if oldw in s:
 neww=(
"if(fd>=0&&fd<EFI_NFD&&!g_files[fd].used){ int found=-1; int want_tid=0; { extern int amni_linux_cur_tid(void); want_tid=amni_linux_cur_tid(); } "
"for(int pass=0;pass<3&&found<0;pass++){ for(int gi=0;gi<FDTAB_NCTX;gi++){ if(!g_fdsave_valid[gi]||gi==g_cur_fdgrp)continue; "
"if(pass==0&&(want_tid<=1||g_fdgrp_idx[gi]!=want_tid))continue; "
"if(pass==1&&gi==0)continue; "
"efi_file_t* e=&g_fdsave[gi][fd]; "
"if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_W||e->kind==FK_SOCKET)){ found=gi; break; } } } "
 )
 s=s.replace(oldw,neww,1)
 print("WR tid-prefer ok")
# After unix recv returns -11, the caller pumps - ensure amni_efi_fd_blocking true for recovered unix
es.write_text(s,encoding="utf-8")
print("r279e: RD/WR recover prefer tid-matched fdgrp")
