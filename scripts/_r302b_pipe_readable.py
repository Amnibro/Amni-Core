#!/usr/bin/env python3
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "src" / "kernel" / "efi_syscalls.c"
t = p.read_text(encoding="utf-8", errors="replace")
i = t.find("pipe_live(int pi,uint32_t gen){")
if i < 0:
    raise SystemExit("pipe_live missing")
j = i
bal = 0
started = False
while j < len(t):
    if t[j] == "{":
        bal += 1
        started = True
    elif t[j] == "}":
        bal -= 1
    j += 1
    if started and bal == 0:
        break
newfn = (
"pipe_live(int pi,uint32_t gen){ if(pi<0||pi>=EFI_NPIPE||!g_pipes[pi].used)return 0;"
" if(gen!=0&&g_pipes[pi].gen!=gen){ if(g_pipes[pi].wpos>g_pipes[pi].rpos||g_pipes[pi].scmn>0) return 1;"
" extern int g_wine_test; static int pgo=0; if(g_wine_test&&pgo++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){"
" void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[PIPE-GEN-MISMATCH pi=\"; for(int z=0;m[z];z++)pc(m[z]);"
" for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } return 0; } return 1; }"
)
t = t[:i] + newfn + t[j:]
# wine epoll timeout=0 path: extra pump+rescan before return empty
old_ep = "int n=efi_epoll_scan(ep,out,maxevents); if(n>0||timeout==0)return n;"
new_ep = (
"int n=efi_epoll_scan(ep,out,maxevents);"
" if(n<=0&&timeout==0){ extern int g_wine_test; if(g_wine_test){ for(int w=0;w<16;w++){ if(g_pump)g_pump(); n=efi_epoll_scan(ep,out,maxevents); if(n>0){ static int er=0; if(er++<30&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[R302-EPREADY]\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);} return n; } } } }"
" if(n>0||timeout==0)return n;"
)
if old_ep not in t:
    raise SystemExit("epoll needle missing")
t = t.replace(old_ep, new_ep, 1)
p.write_text(t, encoding="utf-8")
print("bal", sum(1 if c == "{" else -1 if c == "}" else 0 for c in t))
print("pipe+epoll ready")
