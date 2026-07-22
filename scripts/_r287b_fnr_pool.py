from pathlib import Path
p=Path(__file__).resolve().parents[1]/"src/kernel/efi_syscalls.c"
t=p.read_text(encoding="utf-8",errors="replace")
# 1) FNR pool fallback
old="if (flags & 0x100000) { if (prot == 0) return (void*)(uintptr_t)-17; if (amni_map_high(va, pages) == 0) { memset((void*)(uintptr_t)va, 0, pages * 4096); return (void*)(uintptr_t)va; } return (void*)(uintptr_t)-12; } /* MAP_FIXED_NOREPLACE"
new=(
"if (flags & 0x100000) { if (prot == 0) return (void*)(uintptr_t)-17; if (amni_map_high(va, pages) == 0) { memset((void*)(uintptr_t)va, 0, pages * 4096); return (void*)(uintptr_t)va; } "
"{ extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pages*0x1000ull; "
"if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); "
"{static int pef2=0;if(pef2++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[PE-FNR-POOL va=\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);"
"for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}} "
"return (void*)(uintptr_t)va; } } } return (void*)(uintptr_t)-12; } /* MAP_FIXED_NOREPLACE"
)
if old not in t:
    if "PE-FNR-POOL" in t:
        print("FNR already")
    else:
        print("FNR missing"); raise SystemExit(1)
else:
    t=t.replace(old,new,1); print("FNR ok")
# 2) allow pool-backed FIXED above 32GB (wine PE map addresses like 0x6ffffff40000)
old2="if (va >= 0x800000000ull) return (prot == 0) ? (void*)(uintptr_t)va : (void*)(uintptr_t)-12;"
new2=(
"if (va >= 0x800000000ull) { if (prot == 0) return (void*)(uintptr_t)va; "
"{ extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pages*0x1000ull; "
"if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); "
"{static int peh=0;if(peh++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[PE-HI-POOL va=\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);"
"for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}} "
"return (void*)(uintptr_t)va; } } } if (amni_map_high(va, pages) == 0) { memset((void*)(uintptr_t)va, 0, pages * 4096); return (void*)(uintptr_t)va; } "
"return (void*)(uintptr_t)-12; }"
)
if old2 not in t:
    print("32GB cap missing")
    raise SystemExit(1)
t=t.replace(old2,new2,1)
print("hi pool ok")
p.write_text(t,encoding="utf-8")
print("done")
