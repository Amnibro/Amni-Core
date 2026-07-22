#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
start=s.find("int nf=efi_fd_alloc(); if(nf<0)return nf; g_files[nf].kind=FK_UNIX; g_files[nf].pipe_idx=s2c; g_files[nf].evcount=(uint64_t)c2s;")
if start<0:
 raise SystemExit("start missing")
# find the return nf that belongs to accept - search for ACCEPT-END then return nf
ae=s.find("ACCEPT-END", start)
if ae<0:
 raise SystemExit("ACCEPT-END missing")
end=s.find("return nf; }", ae)
if end<0:
 raise SystemExit("return missing")
end=end+len("return nf; }")
simple=(
"int nf=efi_fd_alloc(); if(nf<0)return nf; g_files[nf].kind=FK_UNIX; g_files[nf].pipe_idx=s2c; g_files[nf].evcount=(uint64_t)c2s; "
"{ extern int g_wine_test; static int ae=0; if(g_wine_test&&ae++<20&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[ACCEPT-END fd=\"; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)nf>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
"const char* m2=\" w=\"; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)s2c>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
"const char* m3=\" r=\"; for(int z=0;m3[z];z++)pc(m3[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)c2s>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } "
"return nf; }"
)
s=s[:start]+simple+s[end:]
# also add fdgrp diagnostic on accept - print g_cur_fdgrp if we can
# find amni_efi_fdtab_switch and ensure wineserver gets unique group - read fdtab_switch for fix idea
p.write_text(s,encoding="utf-8",newline="\n")
print("reverted ACCEPT-DROP; kept ACCEPT-END diag")
assert "ACCEPT-DROP-CLIENT" not in s
assert "ACCEPT-END" in s
