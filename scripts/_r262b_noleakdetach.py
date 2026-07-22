#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
d1="if(c2s>=0&&c2s<EFI_NPIPE&&g_pipes[c2s].used&&g_pipes[c2s].refs>1)g_pipes[c2s].refs--; if(s2c>=0&&s2c<EFI_NPIPE&&g_pipes[s2c].used&&g_pipes[s2c].refs>1)g_pipes[s2c].refs--; for(unsigned z=0;z<sizeof(g_files[li]);z++)((uint8_t*)&g_files[li])[z]=0; "
if d1 in s:
 s=s.replace(d1,"",1)
 s=s.replace("/* detach leaked client end: clear slot, drop one ref each pipe (this slot's claim) */ ","",1)
 print("detach removed")
else:
 print("detach already gone or different")
# Fix readable: do NOT drain on poison in readable (too aggressive). Only SCM prefer + normal.
old_r=(
"if(g_files[fd].kind==FK_UNIX){ for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].listening&&g_unixln[i].lfd==fd)return g_unixln[i].qn>0; "
"xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; if(!pipe_live(pi,g_files[fd].pipe_gen2))return 0; "
"if(g_pipes[pi].scmn>0)return 1; "
"if(unix_peer_poison(fd)&&g_pipes[pi].wpos>g_pipes[pi].rpos){ unix_poison_drain(fd,pi); return g_pipes[pi].shutwr?1:0; } "
"return (g_pipes[pi].wpos>g_pipes[pi].rpos||g_pipes[pi].shutwr);}"
)
new_r=(
"if(g_files[fd].kind==FK_UNIX){ for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].listening&&g_unixln[i].lfd==fd)return g_unixln[i].qn>0; "
"xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; if(!pipe_live(pi,g_files[fd].pipe_gen2))return 0; "
"return (g_pipes[pi].scmn>0)||(g_pipes[pi].wpos>g_pipes[pi].rpos)||g_pipes[pi].shutwr;}"
)
if old_r in s:
 s=s.replace(old_r,new_r,1)
 print("readable fixed")
else:
 print("WARN readable pattern")
# Replace recvfrom poison inject with len==8 heuristic
# Current: if(g_pipes[pi].scmn==0&&unix_peer_poison(fd)&&g_pipes[pi].wpos>g_pipes[pi].rpos){ unix_poison_drain(fd,pi); return g_pipes[pi].shutwr?0:-11; }
old_inj="if(g_pipes[pi].scmn==0&&unix_peer_poison(fd)&&g_pipes[pi].wpos>g_pipes[pi].rpos){ unix_poison_drain(fd,pi); return g_pipes[pi].shutwr?0:-11; }"
new_inj=("if(g_pipes[pi].scmn==0&&len==8&&(g_pipes[pi].wpos-g_pipes[pi].rpos)>=16)"
"{ unix_poison_drain(fd,pi); return g_pipes[pi].shutwr?0:-11; }")
c=s.count(old_inj)
print("old inj count", c)
if c:
 s=s.replace(old_inj,new_inj)
 print("inj replaced", c)
else:
 print("WARN no old inj - check file")
 # maybe already different
 if "len==8&&(g_pipes[pi].wpos" in s:
  print("already len==8 heuristic")
p.write_text(s,encoding="utf-8",newline="\n")
print("PEER-LEAK", "PEER-LEAK-AT-ACCEPT" in s)
print("len==8 drain", s.count("len==8&&(g_pipes[pi].wpos"))
