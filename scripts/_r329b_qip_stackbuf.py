#!/usr/bin/env python3
from pathlib import Path
import sys
p=Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old="else if(cls==0x25u||cls==37u){ uint32_t need=0x40u; if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=need){"
new=(
"else if(cls==0x25u||cls==37u){ uint32_t need=0x40u;"
" if((!buf||(uint64_t)(uintptr_t)buf<0x10000ull)&&g_lx_guest_rsp>=0x10000ull){"
" uint64_t cand=g_lx_guest_rsp+0xA8ull;"
" if(cand>=0x7f0000000000ull&&cand<0x800000000000ull){"
" buf=(uint8_t*)(uintptr_t)cand;"
" if(g_wine_test&&g_lx_ser){ static int qs=0; if(qs++<20){ const char* m=\"[R329-QIP-STACKBUF \"; while(*m)g_lx_ser(*m++); lxhex(cand); g_lx_ser(']'); } }"
" } }"
" if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=need){"
)
if old not in t:
    print("FAIL"); sys.exit(1)
t=t.replace(old,new,1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK", t.count("R329-QIP-STACKBUF"))
