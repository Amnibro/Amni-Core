#!/usr/bin/env python3
import pathlib
p = pathlib.Path(__file__).resolve().parents[1] / "src" / "kernel" / "efi_syscalls.c"
t = p.read_text(encoding="utf-8", errors="replace")
start = t.find("{ extern int g_wine_test; if(g_wine_test&&len>0&&len<=0x4000000ull&&addr&&((flags&0x10)||(flags&0x100000))){")
end = t.find("if (amni_cr3_is_ppvm())", start)
print("block", start, end)
if start < 0 or end < 0:
    raise SystemExit("block not found")
new_block = (
"{ extern int g_wine_test; if(g_wine_test&&len>0&&len<=0x4000000ull&&addr&&((flags&0x10)||(flags&0x100000))){"
"uint64_t want=(len+0xffffull)&~0xffffull; uint64_t va=((uint64_t)(uintptr_t)addr)&~0xffffull;"
"if(va!=0x7ffe0000ull){"
"extern uint64_t g_lx_guest_rsp; uint64_t grsp=g_lx_guest_rsp;"
"uint64_t sl=(grsp>0x2000000ull)?(grsp-0x2000000ull):0, sh=grsp+0x400000ull;"
"int stkov=(grsp&&va<sh&&va+want>sl);"
"int inband=(va>=0x1000000ull&&va+want<=0x20000000ull);"
"if(inband&&!stkov){ uint64_t pg=want/4096;"
"extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pg*0x1000ull;"
"if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ int mr=amni_map_phys(va,pp,pg); if(mr!=0) mr=amni_map_phys_force(va,pp,pg);"
"if(mr==0){ g_ws_pool_cur=pp+ln; memset((void*)(uintptr_t)va,0,(size_t)ln);"
"if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int lf=0;if(lf++<80){const char* m=\"[R300-LOFORCE va=\";"
"for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);"
"g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}}"
"return (void*)(uintptr_t)va; }}}"
"if((flags&0x100000)&&va>=0x10000ull&&va+want<=0x70000000ull) return (void*)(intptr_t)-17; }}}"
)
t = t[:start] + new_block + t[end:]
p.write_text(t, encoding="utf-8")
print("ok: KUSD exempt from NOREPLACE EEXIST")
