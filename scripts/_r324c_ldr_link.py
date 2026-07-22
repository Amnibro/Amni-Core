#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old='if(g_lx_ser){const char* m="[R324-WBOOT img=";while(*m)g_lx_ser(*m++);lxhex((uint64_t)img);g_lx_ser(\']\');}'
new=('if(g_lx_ser){const char* m="[R324-WBOOT img=";while(*m)g_lx_ser(*m++);lxhex((uint64_t)img);g_lx_ser(\']\');}'
' lx_peb_link_mod(0x140000000ull,(uint32_t)img,"wineboot.exe");')
if old not in t:
    print("FAIL wboot log"); sys.exit(1)
t=t.replace(old,new,1)
# also on MZOK path link
old2='if(g_lx_ser){static int ok=0;if(ok++<4){const char* m="[R324-WBOOT-MZOK]";while(*m)g_lx_ser(*m++);}}'
new2='if(g_lx_ser){static int ok=0;if(ok++<4){const char* m="[R324-WBOOT-MZOK]";while(*m)g_lx_ser(*m++);}} lx_peb_link_mod(0x140000000ull,0x7b000u,"wineboot.exe");'
if old2 in t:
    t=t.replace(old2,new2,1)
    print("OK mzok link")
# on MAP success for preferred DLL sizes, link names
old3='g_lx_result=(aliased)?0:((pref&&(uint64_t)rr!=(pref&~0xffffull)&&((uint64_t)rr!=(pref)))?0x40000003ull:0);'
new3=('g_lx_result=(aliased)?0:((pref&&(uint64_t)rr!=(pref&~0xffffull)&&((uint64_t)rr!=(pref)))?0x40000003ull:0);'
' { const char* nm=0; if(want==0x63000ull) nm="kernel32.dll"; else if(want==0x295000ull) nm="kernelbase.dll";'
' else if(want==0xaa000ull) nm="ntdll.dll"; else if(want==0x7b000ull) nm="wineboot.exe";'
' if(nm) lx_peb_link_mod((uint64_t)rr,(uint32_t)(img>0?img:want),nm); }')
if old3 in t and "kernel32.dll" not in t[t.find(old3):t.find(old3)+400]:
    t=t.replace(old3,new3,1)
    print("OK map link")
else:
    print("WARN map link", "kernel32" in t)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r324c")
