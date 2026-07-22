#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"efi_syscalls.c"
t=p.read_text(encoding="utf-8",errors="replace")
old=('int r = amni_map_high(va, pages);\n'
'            if (g_syscall_ctx->ser_putc){ const char* m = (r==0)?"[mmap-high OK]\\r\\n":"[mmap-high FAIL]\\r\\n"; for(int z=0;m[z];z++) g_syscall_ctx->ser_putc(m[z]); }\n'
'            return (void*)(uintptr_t)va;')
new=('int r = amni_map_high(va, pages);\n'
'            if (g_syscall_ctx->ser_putc){ const char* m = (r==0)?"[mmap-high OK]\\r\\n":"[mmap-high FAIL]\\r\\n"; for(int z=0;m[z];z++) g_syscall_ctx->ser_putc(m[z]); }\n'
'            if(r==0){ memset((void*)(uintptr_t)va,0,pages*4096); return (void*)(uintptr_t)va; }\n'
'            { extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pages*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0||amni_map_phys_force(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); return (void*)(uintptr_t)va; } } }\n'
'            return (void*)(intptr_t)-12;')
if old not in t:
    print("FAIL"); i=t.find("mmap-high OK"); print(repr(t[i-100:i+180]) if i>=0 else "none"); sys.exit(1)
p.write_text(t.replace(old,new,1),encoding="utf-8",newline="\n")
print("OK r311b high-fail")
