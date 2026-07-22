#!/usr/bin/env python3
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "src" / "kernel" / "efi_syscalls.c"
t = p.read_text(encoding="utf-8", errors="replace")
old = """    if ((err & 1ull) == 0 && cr2 >= 0x10000ull && cr2 < 0x800000000000ull) {
        int mfb_rc = amni_map_from_boot(cr2 & ~0xFFFull);"""
new = """    if ((err & 1ull) == 0 && cr2 >= 0x10000ull && cr2 < 0x800000000000ull) {
        { extern int g_wine_test; extern uint64_t g_wine_img_base,g_wine_img_end;
          if(g_wine_test&&cr2>=0x100000000ull&&!(cr2>=g_wine_img_base&&cr2<g_wine_img_end)){
            int zr2=amni_map_zero_ro2m(cr2&~0xFFFull);
            if(zr2==0){ static int zf=0; if(zf++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[R302-ZP2M cr2=\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');} g_lazy_faults++; g_reent=0; return 1; }
            int zr=amni_map_zero_ro(cr2&~0xFFFull);
            if(zr==0){ static int zf4=0; if(zf4++<20&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[R302-ZP4K cr2=\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');} g_lazy_faults++; g_reent=0; return 1; }
          }
        }
        int mfb_rc = amni_map_from_boot(cr2 & ~0xFFFull);"""
if old not in t:
    i = t.find("amni_map_from_boot(cr2")
    print(repr(t[i - 150 : i + 80]))
    raise SystemExit("needle missing")
t = t.replace(old, new, 1)
if "AMNI_ZP2M_BATCH = 63" in t:
    t = t.replace("AMNI_ZP2M_BATCH = 63", "AMNI_ZP2M_BATCH = 255", 1)
    print("batch 255")
p.write_text(t, encoding="utf-8")
print("R302-ZP2M", t.count("R302-ZP2M"))
print("bal", sum(1 if c == "{" else -1 if c == "}" else 0 for c in t))
