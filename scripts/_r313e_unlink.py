#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old='if(g_lx_ser){const char* m="[R309-NOCLR]";while(*m)g_lx_ser(*m++);} { const char* nm="module.dll"; if(img==0x63000) nm="kernel32.dll"; else if(img==0x295000) nm="kernelbase.dll"; else if(img==0xaa000) nm="ntdll.dll"; else if(img==0xce000) nm="ucrtbase.dll"; lx_peb_link_mod((uint64_t)rr,(uint32_t)img,nm); }'
new='if(g_lx_ser){const char* m="[R309-NOCLR]";while(*m)g_lx_ser(*m++);}'
if old not in t:
    i=t.find("lx_peb_link_mod")
    print("FAIL",i,repr(t[i-150:i+100]) if i>0 else None)
    sys.exit(1)
t=t.replace(old,new,1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r313e no link call")
