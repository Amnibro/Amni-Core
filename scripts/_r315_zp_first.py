#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"efi_syscalls.c"
t=p.read_text(encoding="utf-8",errors="replace")
old=('if(g_wine_test&&cr2>=0x100000000ull&&!(cr2>=g_wine_img_base&&cr2<g_wine_img_end)){\n'
'            static uint64_t bulk_cur=0; uint64_t bot=0x100000000ull; uint64_t span=0x200000ull*4096ull;\n'
'            if(!bulk_cur||cr2>bulk_cur) bulk_cur=cr2&~0x1FFFFFull;\n'
'            if(bulk_cur>=bot){ uint64_t n=0,f=0; uint64_t v=bulk_cur;\n'
'              for(int k=0;k<32&&v>=bot;k++){ if(amni_map_zero_ro2m(v)==0)n++; else f++; if(v<bot+span){v=bot;break;} v-=span; }\n'
'              bulk_cur=v;\n'
'              if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int bc=0;if(bc++<80){const char* m="[R305-BULK n=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);\n'
'                for(int z=28;z>=0;z-=4){int d=(int)((n>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}\n'
'                const char* m2=" f=";for(int z=0;m2[z];z++)g_syscall_ctx->ser_putc(m2[z]);\n'
'                for(int z=28;z>=0;z-=4){int d=(int)((f>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}\n'
'                const char* m3=" cur=";for(int z=0;m3[z];z++)g_syscall_ctx->ser_putc(m3[z]);\n'
'                for(int z=44;z>=0;z-=4){int d=(int)((bulk_cur>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}\n'
'                g_syscall_ctx->ser_putc(\']\');}}\n'
'              g_lazy_faults++; g_reent=0; return 1; }\n'
'            int zr2=amni_map_zero_ro2m(cr2&~0xFFFull);\n'
'            if(zr2==0){ static int zf=0; if(zf++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R302-ZP2M cr2=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}g_syscall_ctx->ser_putc(\']\');} g_lazy_faults++; g_reent=0; return 1; }\n'
'            int zr=amni_map_zero_ro(cr2&~0xFFFull);\n'
'            if(zr==0){ static int zf4=0; if(zf4++<20&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R302-ZP4K cr2=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}g_syscall_ctx->ser_putc(\']\');} g_lazy_faults++; g_reent=0; return 1; }\n'
'          }')
new=('if(g_wine_test&&cr2>=0x100000000ull&&!(cr2>=g_wine_img_base&&cr2<g_wine_img_end)){\n'
'            int zr2=amni_map_zero_ro2m(cr2&~0xFFFull);\n'
'            if(zr2==0){ static int zf=0; if(zf++<80&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R315-ZP2M cr2=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}g_syscall_ctx->ser_putc(\']\');} g_lazy_faults++; g_reent=0; return 1; }\n'
'            int zr=amni_map_zero_ro(cr2&~0xFFFull);\n'
'            if(zr==0){ static int zf4=0; if(zf4++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R315-ZP4K cr2=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}g_syscall_ctx->ser_putc(\']\');} g_lazy_faults++; g_reent=0; return 1; }\n'
'            static uint64_t bulk_cur=0; uint64_t bot=0x100000000ull; uint64_t span=0x200000ull*4096ull;\n'
'            if(!bulk_cur||cr2>bulk_cur) bulk_cur=cr2&~0x1FFFFFull;\n'
'            if(bulk_cur>=bot){ uint64_t n=0,f=0; uint64_t v=bulk_cur;\n'
'              for(int k=0;k<32&&v>=bot;k++){ if(amni_map_zero_ro2m(v)==0)n++; else f++; if(v<bot+span){v=bot;break;} v-=span; }\n'
'              bulk_cur=v;\n'
'              if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int bc=0;if(bc++<40){const char* m="[R305-BULK n=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);\n'
'                for(int z=28;z>=0;z-=4){int d=(int)((n>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}\n'
'                const char* m2=" f=";for(int z=0;m2[z];z++)g_syscall_ctx->ser_putc(m2[z]);\n'
'                for(int z=28;z>=0;z-=4){int d=(int)((f>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}\n'
'                const char* m3=" cur=";for(int z=0;m3[z];z++)g_syscall_ctx->ser_putc(m3[z]);\n'
'                for(int z=44;z>=0;z-=4){int d=(int)((bulk_cur>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}\n'
'                g_syscall_ctx->ser_putc(\']\');}}\n'
'              g_lazy_faults++; g_reent=0; return 1; }\n'
'          }')
if old not in t:
    print("FAIL"); i=t.find("R305-BULK"); print("idx",i); sys.exit(1)
p.write_text(t.replace(old,new,1),encoding="utf-8",newline="\n")
print("OK r315 ZP-first")
