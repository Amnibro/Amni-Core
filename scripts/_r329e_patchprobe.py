#!/usr/bin/env python3
from pathlib import Path
import sys
p=Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old="if(jp[0]==0x41u&&jp[1]==0xbfu){"
new=("if(g_lx_ser){static int pm=0;if(pm++<5){const char* m=\"[R329-PATCHPROBE \";while(*m)g_lx_ser(*m++);"
"lxhex((uint64_t)(uintptr_t)jp);g_lx_ser(' ');lxhex((uint64_t)jp[0]);g_lx_ser(' ');lxhex((uint64_t)jp[1]);g_lx_ser(']');}}"
" if(jp[0]==0x41u&&jp[1]==0xbfu){")
if old not in t:
    print("FAIL"); sys.exit(1)
t=t.replace(old,new,1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK")
