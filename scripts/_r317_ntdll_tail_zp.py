#!/usr/bin/env python3
import pathlib,sys
root=pathlib.Path(__file__).resolve().parents[1]
esc=root/"src"/"kernel"/"efi_syscalls.c"
lx=root/"src"/"kernel"/"linuxabi.c"
t=esc.read_text(encoding="utf-8",errors="replace")
old=('if(g_wine_test&&cr2>=0x100000000ull&&!(cr2>=g_wine_img_base&&cr2<g_wine_img_end)){\n'
'            int zr2=amni_map_zero_ro2m(cr2&~0xFFFull);\n'
'            if(zr2==0){ static int zf=0; if(zf++<80&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R315-ZP2M cr2=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}g_syscall_ctx->ser_putc(\']\');} g_lazy_faults++; g_reent=0; return 1; }\n'
'            int zr=amni_map_zero_ro(cr2&~0xFFFull);\n'
'            if(zr==0){ static int zf4=0; if(zf4++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R315-ZP4K cr2=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}g_syscall_ctx->ser_putc(\']\');} g_lazy_faults++; g_reent=0; return 1; }\n'
'            static uint64_t bulk_cur=0; uint64_t bot=0x100000000ull; uint64_t span=0x200000ull*4096ull;\n')
new=('if(g_wine_test&&cr2>=0x100000000ull&&!(cr2>=g_wine_img_base&&cr2<g_wine_img_end)){\n'
'            int ntdll_band=(cr2>=0x6ffffff40000ull&&cr2<0x700000000000ull);\n'
'            int pe_mod=(cr2>=0x170000000ull&&cr2<0x180000000ull);\n'
'            if(ntdll_band||pe_mod){\n'
'              int zr2=amni_map_zero_ro2m(cr2&~0xFFFull);\n'
'              if(zr2==0){ static int zf=0; if(zf++<80&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R317-ZP2M cr2=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}g_syscall_ctx->ser_putc(\']\');} g_lazy_faults++; g_reent=0; return 1; }\n'
'              int zr=amni_map_zero_ro(cr2&~0xFFFull);\n'
'              if(zr==0){ static int zf4=0; if(zf4++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R317-ZP4K cr2=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}g_syscall_ctx->ser_putc(\']\');} g_lazy_faults++; g_reent=0; return 1; }\n'
'            }\n'
'            static uint64_t bulk_cur=0; uint64_t bot=0x100000000ull; uint64_t span=0x200000ull*4096ull;\n')
if old not in t:
    print("FAIL efi block"); i=t.find("R315-ZP2M"); print("idx",i); print(repr(t[i-80:i+120]) if i>=0 else None); sys.exit(1)
esc.write_text(t.replace(old,new,1),encoding="utf-8",newline="\n")
print("OK efi r317 gate ZP to ntdll/pe_mod only")
t2=lx.read_text(encoding="utf-8",errors="replace")
old3='g_lx_result=(aliased)?0:((pref&&(uint64_t)rr!=(pref&~0xffffull)&&((uint64_t)rr!=(pref)))?0x40000003ull:0);'
new3=('if(aliased){ uint64_t ab=(uint64_t)rr; extern int amni_map_zero_ro(uint64_t); for(uint64_t va=(ab+0xaa000ull)&~0xfffull;va<ab+0xb0000ull;va+=0x1000ull) amni_map_zero_ro(va); if(g_lx_ser){const char* m="[R317-TAIL]";while(*m)g_lx_ser(*m++);} }'
' g_lx_result=(aliased)?0:((pref&&(uint64_t)rr!=(pref&~0xffffull)&&((uint64_t)rr!=(pref)))?0x40000003ull:0);')
if old3 not in t2:
    print("FAIL result block"); i=t2.find("g_lx_result=(aliased)"); print(repr(t2[i:i+120]) if i>=0 else None); sys.exit(1)
if "R317-TAIL" in t2:
    print("already has R317-TAIL")
else:
    t2=t2.replace(old3,new3,1)
    lx.write_text(t2,encoding="utf-8",newline="\n")
    print("OK linuxabi R317-TAIL")
