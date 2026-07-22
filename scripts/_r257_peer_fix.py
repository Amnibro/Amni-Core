#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
print("NPIPE128", "#define EFI_NPIPE 128" in s)
print("epoll8", "(g_pipes[pr].wpos-g_pipes[pr].rpos)>=8)cap=1" in s)
idx=s.find(' PEER')
print("PEER idx", idx)
if idx<0:
 raise SystemExit("no PEER marker")
# show context
print(repr(s[idx-80:idx+200]))
# Strengthen: when PEER found during scm_send, detach peer end from THIS table only
# (do not free pipes — remote table still owns them; just clear the local alias so
# receive_fd cannot read our own send_client_fd write via a forked client-end copy).
old='const char* m8=" PEER"; for(int z=0;m8[z];z++)pc(m8[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi2>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} break;'
# Use a simpler unique substring
old2='const char* m8=" PEER";'
if old2 not in s:
 raise SystemExit("PEER string missing")
# Replace the whole for-loop body via unique window
start=s.find('for(int pi2=3;pi2<EFI_NFD;pi2++){')
if start<0:
 raise SystemExit("pi2 loop missing")
end=s.find("pc(']'); } }", start)
if end<0:
 raise SystemExit("end marker missing")
# include through pc(']'); } }  of scm_send diag - careful
# Find: for(int pi2=... break; } } pc(']'); } }
frag=s[start:start+500]
print("FRAG:", repr(frag[:400]))
new_loop=(
"for(int pi2=3;pi2<EFI_NFD;pi2++){ if(pi2!=fd&&g_files[pi2].used&&g_files[pi2].kind==FK_UNIX&&(int)g_files[pi2].evcount==pi){"
" const char* m8=\" PEER\"; for(int z=0;m8[z];z++)pc(m8[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}"
" /* round 257: detach local alias of the peer end so this table cannot recvmsg its own send_client_fd (4-byte) writes — wineserver receive_fd expects 8-byte send_fd; reading our outbound 4-byte handle kills the process with partial recvmsg 4 */"
" g_files[pi2].used=0; g_files[pi2].kind=FK_FILE; g_files[pi2].pipe_idx=-1; g_files[pi2].evcount=(uint64_t)-1;"
" break; } } "
)
# locate exact end of pi2 loop: "break; } }"
b=s.find("break; } } pc(']'); } }", start)
if b<0:
 # try without space variants
 b=s.find("break;", start)
 print("break at", b, repr(s[b:b+80]))
 raise SystemExit("break pattern missing")
end=b+len("break; } } ")
old_loop=s[start:end]
print("OLD_LOOP len", len(old_loop))
s=s[:start]+new_loop+s[end:]
p.write_text(s,encoding="utf-8",newline="\n")
print("peer detach installed")
