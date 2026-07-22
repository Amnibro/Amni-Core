#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
# Message-boundary for FK_UNIX recvfrom: when SCM is queued, do not read past the first
# pending SCM message end (scmpos[0]). Prevents a 4-byte send_client_fd and an 8-byte
# send_fd from being glued into one recvmsg (stream desync). Also: if the complete
# next SCM message is exactly 4 bytes and the caller asked for >=8, log [RV4-WANT8]
# (server receive_fd vs client receive_fd size mismatch lead).
old="if(g_files[fd].kind==FK_UNIX){ xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; if(pi<0||pi>=EFI_NPIPE||!g_pipes[pi].used)return 0; uint64_t avail=g_pipes[pi].wpos-g_pipes[pi].rpos;"
if old not in s:
 # try alternate spacing
 idx=s.find("if(g_files[fd].kind==FK_UNIX){ xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount;")
 print("idx", idx)
 if idx<0:
  raise SystemExit("recvfrom FK_UNIX not found")
 print(repr(s[idx:idx+200]))
 raise SystemExit("pattern mismatch")
new=(
"if(g_files[fd].kind==FK_UNIX){ xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; if(pi<0||pi>=EFI_NPIPE||!g_pipes[pi].used)return 0; uint64_t avail=g_pipes[pi].wpos-g_pipes[pi].rpos;"
" /* round 258: SCM message boundary -- if an SCM entry is pending, cap the readable span to that message's byte range so send_client_fd (4) and send_fd (8) cannot be fused into one recvmsg */"
" if(g_pipes[pi].scmn>0&&g_pipes[pi].scmpos[0]>g_pipes[pi].rpos){ uint64_t mlen=g_pipes[pi].scmpos[0]-g_pipes[pi].rpos; if(mlen>0&&mlen<avail)avail=mlen;"
" { extern int g_wine_test; static int rv48=0; if(g_wine_test&&mlen==4&&len>=8&&rv48++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[RV4-WANT8 fd=\"; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=\" pi=\"; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } }"
)
s=s.replace(old,new,1)
# Also free fdgrp on wine process exit - find amni_efi_fdtab_switch and add free helper call site in close? 
# Simpler: on fdtab_switch when new CR3 and no free slots, reclaim slots for dead CR3s.
# For now just message boundary.
assert "[RV4-WANT8" in s
p.write_text(s,encoding="utf-8",newline="\n")
print("r258 message-boundary patch applied")
print("NPIPE", 128 if "#define EFI_NPIPE 128" in s else "???")
