#!/usr/bin/env python3
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "src" / "kernel" / "efi_syscalls.c"
t = p.read_text(encoding="utf-8", errors="replace")
old = """        { extern int g_wine_test; extern uint64_t g_wine_img_base,g_wine_img_end;
          if(g_wine_test&&cr2>=0x100000000ull&&!(cr2>=g_wine_img_base&&cr2<g_wine_img_end)){
            int zr2=amni_map_zero_ro2m(cr2&~0xFFFull);
            if(zr2==0){ static int zf=0; if(zf++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[R302-ZP2M cr2=\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');} g_lazy_faults++; g_reent=0; return 1; }
            int zr=amni_map_zero_ro(cr2&~0xFFFull);
            if(zr==0){ static int zf4=0; if(zf4++<20&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[R302-ZP4K cr2=\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');} g_lazy_faults++; g_reent=0; return 1; }
          }
        }"""
new = """        { extern int g_wine_test; extern uint64_t g_wine_img_base,g_wine_img_end;
          if(g_wine_test&&cr2>=0x100000000ull&&!(cr2>=g_wine_img_base&&cr2<g_wine_img_end)){
            static int bulk=0;
            if(!bulk){ bulk=1; uint64_t top=cr2&~0x1FFFFFull; uint64_t bot=0x100000000ull; uint64_t span=0x200000ull*4096ull; uint64_t n=0,f=0;
              for(uint64_t v=top;;){ if(amni_map_zero_ro2m(v)==0)n++; else f++;
                if(v<bot+span){ if(v>bot)amni_map_zero_ro2m(bot+0x1FFFFFull); break; }
                v-=span; if(n+f>4096ull)break; }
              if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[R304-BULK n=\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);
                for(int z=28;z>=0;z-=4){int d=(int)((n>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
                const char* m2=\" f=\";for(int z=0;m2[z];z++)g_syscall_ctx->ser_putc(m2[z]);
                for(int z=28;z>=0;z-=4){int d=(int)((f>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
                g_syscall_ctx->ser_putc(']');}
              g_lazy_faults++; g_reent=0; return 1; }
            int zr2=amni_map_zero_ro2m(cr2&~0xFFFull);
            if(zr2==0){ static int zf=0; if(zf++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[R302-ZP2M cr2=\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');} g_lazy_faults++; g_reent=0; return 1; }
            int zr=amni_map_zero_ro(cr2&~0xFFFull);
            if(zr==0){ static int zf4=0; if(zf4++<20&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[R302-ZP4K cr2=\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');} g_lazy_faults++; g_reent=0; return 1; }
          }
        }"""
if old not in t:
    i = t.find("R302-ZP2M")
    print(repr(t[i - 280 : i + 80]))
    raise SystemExit("needle missing")
t = t.replace(old, new, 1)
p.write_text(t, encoding="utf-8")
print("R304-BULK", t.count("R304-BULK"))
print("bal", sum(1 if c == "{" else -1 if c == "}" else 0 for c in t))
