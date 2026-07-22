#!/usr/bin/env python3
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "src" / "kernel" / "efi_syscalls.c"
t = p.read_text(encoding="utf-8", errors="replace")
# Replace FK_UNIX branch in efi_fd_readable to prefer data-present over gen
old = (
"if(g_files[fd].kind==FK_UNIX){ for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].listening&&g_unixln[i].lfd==fd)return g_unixln[i].qn>0; "
"xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; if(!pipe_live(pi,g_files[fd].pipe_gen2))return 0; "
"return (g_pipes[pi].scmn>0)||(g_pipes[pi].wpos>g_pipes[pi].rpos)||g_pipes[pi].shutwr;}"
)
new = (
"if(g_files[fd].kind==FK_UNIX){ for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].listening&&g_unixln[i].lfd==fd)return g_unixln[i].qn>0; "
"xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; "
"if(pi>=0&&pi<EFI_NPIPE&&g_pipes[pi].used&&((g_pipes[pi].scmn>0)||(g_pipes[pi].wpos>g_pipes[pi].rpos)||g_pipes[pi].shutwr)) return 1; "
"if(!pipe_live(pi,g_files[fd].pipe_gen2))return 0; "
"return (g_pipes[pi].scmn>0)||(g_pipes[pi].wpos>g_pipes[pi].rpos)||g_pipes[pi].shutwr;}"
)
if old not in t:
    i = t.find("if(g_files[fd].kind==FK_UNIX){ for(int i=0;i<EFI_NUNIX")
    print(repr(t[i : i + 280]))
    raise SystemExit("readable needle missing")
t = t.replace(old, new, 1)
# In epoll_scan after building got, wine: if still no events but any interest unix has data on either pipe, force POLLIN
old_scan = "if(efi_fd_readable(fd))got|=1u; if((want&4u)&&efi_fd_writable(fd))got|=4u; if(efi_fd_hup(fd))got|=0x10u; if(!got)continue;"
new_scan = (
"if(efi_fd_readable(fd))got|=1u; if((want&4u)&&efi_fd_writable(fd))got|=4u; if(efi_fd_hup(fd))got|=0x10u; "
"{ extern int g_wine_test; if(g_wine_test&&!(got&1u)&&fd>=0&&fd<EFI_NFD&&g_files[fd].used&&g_files[fd].kind==FK_UNIX){"
" int pr=(int)g_files[fd].evcount;"
" if(pr>=0&&pr<EFI_NPIPE&&g_pipes[pr].used&&(g_pipes[pr].wpos>g_pipes[pr].rpos||g_pipes[pr].scmn>0||g_pipes[pr].shutwr)){"
" got|=1u; static int ef=0; if(ef++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[R303-FORCE-IN fd=\";"
" for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]); for(int z=8;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);"
" g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} g_syscall_ctx->ser_putc(']');} } } }"
" if(!got)continue;"
)
if old_scan not in t:
    raise SystemExit("scan needle missing")
t = t.replace(old_scan, new_scan, 1)
p.write_text(t, encoding="utf-8")
print("bal", sum(1 if c == "{" else -1 if c == "}" else 0 for c in t))
print("R303 force-in", t.count("R303-FORCE-IN"))
