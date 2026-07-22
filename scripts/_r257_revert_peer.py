#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
start=s.find("for(int pi2=3;pi2<EFI_NFD;pi2++){")
if start<0:
 raise SystemExit("pi2 loop missing")
# find end of this loop including trailing space before pc(']')
marker="break; } } pc(']'); } }"
end=s.find(marker, start)
if end<0:
 raise SystemExit("end marker missing")
end=end+len("break; } } ")
new=(
"for(int pi2=3;pi2<EFI_NFD;pi2++){ if(pi2!=fd&&g_files[pi2].used&&g_files[pi2].kind==FK_UNIX&&(int)g_files[pi2].evcount==pi){"
" const char* m8=\" PEER\"; for(int z=0;m8[z];z++)pc(m8[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}"
" break; } } "
)
s=s[:start]+new+s[end:]
# ensure no used=0 detach remains in scm_send PEER block
assert "g_files[pi2].used=0" not in s[s.find("for(int pi2=3"):s.find("for(int pi2=3")+400]
p.write_text(s,encoding="utf-8",newline="\n")
print("reverted PEER to diag-only")
print("NPIPE128", "#define EFI_NPIPE 128" in s)
print("epoll8", "(g_pipes[pr].wpos-g_pipes[pr].rpos)>=8)cap=1" in s)
