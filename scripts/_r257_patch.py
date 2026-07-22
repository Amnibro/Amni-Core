#!/usr/bin/env python3
import pathlib
path=pathlib.Path("src/kernel/efi_syscalls.c")
s=path.read_text(encoding="utf-8",errors="replace")
assert "#define EFI_NPIPE 32" in s
s=s.replace("#define EFI_NPIPE 32","#define EFI_NPIPE 128",1)
old="if(pr>=0&&pr<EFI_NPIPE&&g_pipes[pr].used&&g_pipes[pr].scmn>0)cap=1;"
new="if(pr>=0&&pr<EFI_NPIPE&&g_pipes[pr].used&&g_pipes[pr].scmn>0&&(g_pipes[pr].wpos-g_pipes[pr].rpos)>=8)cap=1;"
assert old in s, "cap=1 pattern missing"
s=s.replace(old,new,1)
old2="if((int)g_files[fd].evcount==pi){const char* m7=\" LOOP\"; for(int z=0;m7[z];z++)pc(m7[z]);} pc(']'); } }"
new2="if((int)g_files[fd].evcount==pi){const char* m7=\" LOOP\"; for(int z=0;m7[z];z++)pc(m7[z]);} for(int pi2=3;pi2<EFI_NFD;pi2++){ if(pi2!=fd&&g_files[pi2].used&&g_files[pi2].kind==FK_UNIX&&(int)g_files[pi2].evcount==pi){ const char* m8=\" PEER\"; for(int z=0;m8[z];z++)pc(m8[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} break; } } pc(']'); } }"
if old2 in s:
 s=s.replace(old2,new2,1)
 print("scm_send PEER diag installed")
else:
 print("scm_send LOOP marker not exact; skipping PEER diag")
path.write_text(s,encoding="utf-8",newline="\n")
print("patched",path,"npipe=128 epoll>=8")
