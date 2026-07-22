from pathlib import Path
p=Path(__file__).resolve().parents[1]/"src/kernel/efi_syscalls.c"
t=p.read_text(encoding="utf-8",errors="replace")
old=(
"if (addr) { uint64_t va = ((uint64_t)(uintptr_t)addr) & ~0xFFFull;\n"
"            if (va >= 0x100000000ull && va < 0x800000000000ull) { if (prot == 0) return (void*)(uintptr_t)va; if (amni_map_high(va, pages) == 0) { memset((void*)(uintptr_t)va, 0, pages * 4096); return (void*)(uintptr_t)va; } return (void*)(uintptr_t)-12; } }"
)
new=(
"if (addr) { uint64_t va = ((uint64_t)(uintptr_t)addr) & ~0xFFFull;\n"
"            if (va >= 0x100000000ull && va < 0x800000000000ull) { if (prot == 0) return (void*)(uintptr_t)va; if (amni_map_high(va, pages) == 0) { memset((void*)(uintptr_t)va, 0, pages * 4096); return (void*)(uintptr_t)va; } "
"{ extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pages*0x1000ull; "
"if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); "
"{static int pef=0;if(pef++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[PE-MAP-POOL va=\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);"
"for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}"
"const char* m2=\" n=\";for(int z=0;m2[z];z++)g_syscall_ctx->ser_putc(m2[z]);"
"for(int z=28;z>=0;z-=4){int d=(int)((pages>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}"
"g_syscall_ctx->ser_putc(']');}} return (void*)(uintptr_t)va; } } } return (void*)(uintptr_t)-12; } }"
)
if old not in t:
    print("spawned block missing")
    i=t.find("va >= 0x100000000ull && va < 0x800000000000ull")
    print(repr(t[i-100:i+250]) if i>=0 else "no")
    raise SystemExit(1)
t=t.replace(old,new,1)
print("spawned PE-MAP-POOL ok")
old_ppvm=(
"if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); return (void*)(uintptr_t)va; } } } return (void*)(uintptr_t)va; } /* PPVM mmap:"
)
new_ppvm=(
"if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); return (void*)(uintptr_t)va; } } "
"if(addr&&amni_map_high(va,pages)==0){ memset((void*)(uintptr_t)va,0,pages*4096); return (void*)(uintptr_t)va; } } return (void*)(uintptr_t)va; } /* PPVM mmap:"
)
if old_ppvm in t:
    t=t.replace(old_ppvm,new_ppvm,1)
    print("ppvm fallback ok")
else:
    print("ppvm block skip")
p.write_text(t,encoding="utf-8")
print("done",p.stat().st_size)
