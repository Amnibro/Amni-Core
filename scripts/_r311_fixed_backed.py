#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"efi_syscalls.c"
t=p.read_text(encoding="utf-8",errors="replace")
old='if ((flags & 0x10) || va == 0x7ffe0000ull) { memset((void*)(uintptr_t)va, 0, pages * 4096); return (void*)(uintptr_t)va; } /* MAP_FIXED, OR the KUSER_SHARED_DATA page: a shared system page every wine process maps at 0x7ffe0000, but EFI AllocateAddress is global so the 2nd+ process fails it (wine uses MAP_FIXED_NOREPLACE 0x100000 here, not MAP_FIXED) -> reuse in place instead of relocating (was c0000018: failed to map shared user data) */'
new=('if ((flags & 0x10) || va == 0x7ffe0000ull) {'
' if(prot!=0&&va!=0x7ffe0000ull){'
' if(amni_map_high(va,pages)==0){ memset((void*)(uintptr_t)va,0,pages*4096);'
' {static int r311=0;if(r311++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R311-FIXED-HI va=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}g_syscall_ctx->ser_putc(\']\');}}'
' return (void*)(uintptr_t)va; }'
' { extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pages*0x1000ull;'
' if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln;'
' if(amni_map_phys(va,pp,pages)==0||amni_map_phys_force(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln);'
' {static int r311p=0;if(r311p++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R311-FIXED-POOL va=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}g_syscall_ctx->ser_putc(\']\');}}'
' return (void*)(uintptr_t)va; } } }'
' return (void*)(intptr_t)-12; }'
' memset((void*)(uintptr_t)va, 0, pages * 4096); return (void*)(uintptr_t)va; }')
if old not in t:
    print("FAIL: anchor missing")
    i=t.find("if ((flags & 0x10) || va == 0x7ffe0000ull)")
    print("idx",i)
    if i>=0: print(repr(t[i:i+220]))
    sys.exit(1)
t=t.replace(old,new,1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r311 efi_syscalls FIXED-backed",p)
