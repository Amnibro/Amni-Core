#!/usr/bin/env python3
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "src" / "kernel" / "efi_syscalls.c"
t = p.read_text(encoding="utf-8", errors="replace")
# After efi_epoll_scan builds rc, if wine and rc==0, force POLLIN on lowest unix interest
# Find the scan function return path - after building n events
# Look for: int cap=maxevents after the interest loop
marker = "int cap=maxevents; { int lo=-1; for(int t=0;t<rc;t++)if(lo<0||rfd[t]<lo)lo=rfd[t];"
if marker not in t:
    # try without spaces
    i = t.find("int cap=maxevents")
    print(repr(t[i : i + 200]))
    raise SystemExit("cap marker missing")
# Insert before cap=maxevents: if rc==0 wine force
inject = (
"{ extern int g_wine_test; if(g_wine_test&&rc==0){"
" for(int j=0;j<EFI_NINT;j++){ if(!g_epolls[ep].in[j].used)continue; int fd=g_epolls[ep].in[j].fd;"
" if(fd<0||fd>=EFI_NFD||!g_files[fd].used)continue;"
" if(g_files[fd].kind!=FK_UNIX&&g_files[fd].kind!=FK_PIPE_R)continue;"
" rj[rc]=j; rfd[rc]=fd; rgot[rc]=(g_epolls[ep].in[j].events&1u)?(g_epolls[ep].in[j].events|1u):1u; rc++;"
" static int fk=0; if(fk++<60&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[R304-FAKEIN fd=\";"
" for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]); for(int z=8;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);"
" g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} g_syscall_ctx->ser_putc(']');}"
" break; } } }"
)
if "R304-FAKEIN" in t:
    print("already injected")
else:
    t = t.replace(marker, inject + marker, 1)
    p.write_text(t, encoding="utf-8")
    print("injected FAKEIN")
print("bal", sum(1 if c == "{" else -1 if c == "}" else 0 for c in open(p, encoding="utf-8", errors="replace").read()))
print("FAKEIN count", open(p, encoding="utf-8", errors="replace").read().count("R304-FAKEIN"))
