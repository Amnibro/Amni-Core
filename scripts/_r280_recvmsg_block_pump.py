#!/usr/bin/env python3
from pathlib import Path
# 1) wine unix always blocking
es=Path("src/kernel/efi_syscalls.c")
s=es.read_text(encoding="utf-8",errors="replace")
old="int amni_efi_fd_blocking(int fd){ if(fd<0||fd>=EFI_NFD||!g_files[fd].used||g_files[fd].nb)return 0; int k=g_files[fd].kind; return (k==FK_PIPE_R||k==FK_PIPE_W||k==FK_UNIX)?1:0; }"
new=(
"int amni_efi_fd_blocking(int fd){ if(fd<0||fd>=EFI_NFD||!g_files[fd].used)return 0; int k=g_files[fd].kind; "
"{ extern int g_wine_test; if(g_wine_test&&k==FK_UNIX){ g_files[fd].nb=0; return 1; } } "
"if(g_files[fd].nb)return 0; return (k==FK_PIPE_R||k==FK_PIPE_W||k==FK_UNIX)?1:0; }"
)
if old not in s: raise SystemExit("blocking not found")
s=s.replace(old,new,1)
es.write_text(s,encoding="utf-8")
print("efi: wine UNIX always blocking")
# 2) case 47 stronger pump + re-recover each iteration
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
old=(
"case 47: { if(!a1||!g_lx_api||!g_lx_api->sys_recvfrom)return -38; uint8_t* m=(uint8_t*)(uintptr_t)a1; uint64_t iovp=*(uint64_t*)(void*)(m+16),iovn=*(uint64_t*)(void*)(m+24); if(!iovp||!iovn)return -14; uint8_t* iov=(uint8_t*)(uintptr_t)iovp; uint64_t name=*(uint64_t*)(void*)(m+0); int64_t tot=0; for(uint64_t i=0;i<iovn;i++){ uint64_t base=*(uint64_t*)(void*)(iov+16*i+0),blen=*(uint64_t*)(void*)(iov+16*i+8); if(!blen)continue; int64_t r=g_lx_api->sys_recvfrom((int)a0,(void*)(uintptr_t)base,blen,(i==0)?(void*)(uintptr_t)name:0); if(r==-11&&i==0&&tot==0){ extern int amni_efi_fd_blocking(int); if(amni_efi_fd_blocking((int)a0)){ int it=0; while(r==-11&&it++<6000){ if(g_lx_clone_cur)lx_park(); else amni_linux_pump_threads(); r=g_lx_api->sys_recvfrom((int)a0,(void*)(uintptr_t)base,blen,(void*)(uintptr_t)name); } } } if(r<0){ if(tot>0)break; (m)?(*(int32_t*)(void*)(m+48)=0,0):0; return r; } tot+=r; if((uint64_t)r<blen)break; }"
)
if old not in s:
 i=s.find("case 47:")
 print(repr(s[i:i+400]))
 raise SystemExit("case47 head not found")
new=(
"case 47: { if(!a1||!g_lx_api||!g_lx_api->sys_recvfrom)return -38; uint8_t* m=(uint8_t*)(uintptr_t)a1; uint64_t iovp=*(uint64_t*)(void*)(m+16),iovn=*(uint64_t*)(void*)(m+24); if(!iovp||!iovn)return -14; uint8_t* iov=(uint8_t*)(uintptr_t)iovp; uint64_t name=*(uint64_t*)(void*)(m+0); int64_t tot=0; for(uint64_t i=0;i<iovn;i++){ uint64_t base=*(uint64_t*)(void*)(iov+16*i+0),blen=*(uint64_t*)(void*)(iov+16*i+8); if(!blen)continue; int64_t r=g_lx_api->sys_recvfrom((int)a0,(void*)(uintptr_t)base,blen,(i==0)?(void*)(uintptr_t)name:0); if(r==-11&&i==0&&tot==0){ extern int amni_efi_fd_blocking(int); extern int g_wine_test; int blk=amni_efi_fd_blocking((int)a0)||g_wine_test; if(blk){ int it=0; while(r==-11&&it++<30000){ if(g_lx_clone_cur){ for(int pz=0;pz<LX_NTH;pz++){ if(!lx_run_one())break; } lx_park(); } else { for(int pz=0;pz<8;pz++){ if(!lx_run_one())amni_linux_pump_threads(); } } r=g_lx_api->sys_recvfrom((int)a0,(void*)(uintptr_t)base,blen,(void*)(uintptr_t)name); if((it%500)==0&&g_wine_test&&g_lx_ser){ const char* ms=\"[RMSG-WAIT fd=\"; while(*ms)g_lx_ser(*ms++); lxhex(a0); const char* m2=\" it=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)it); g_lx_ser(']'); } } } } if(r<0){ if(tot>0)break; (m)?(*(int32_t*)(void*)(m+48)=0,0):0; return r; } tot+=r; if((uint64_t)r<blen)break; }"
)
s=s.replace(old,new,1)
lp.write_text(s,encoding="utf-8")
print("linuxabi: case47 wine always pumps on EAGAIN")
