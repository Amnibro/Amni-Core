#!/usr/bin/env python3
import pathlib,re
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
# strip call sites only
t2=t
t2=t2.replace(' lx_peb_link_mod(0x140000000ull,(uint32_t)img,"wineboot.exe");','')
t2=t2.replace(' lx_peb_link_mod(0x140000000ull,0x7b000u,"wineboot.exe");','')
blk=(' { const char* nm=0; if(want==0x63000ull) nm="kernel32.dll"; else if(want==0x295000ull) nm="kernelbase.dll";'
' else if(want==0xaa000ull) nm="ntdll.dll"; else if(want==0x7b000ull) nm="wineboot.exe";'
' if(nm) lx_peb_link_mod((uint64_t)rr,(uint32_t)(img>0?img:want),nm); }')
t2=t2.replace(blk,'')
print("calls left", t2.count("lx_peb_link_mod("))
p.write_text(t2,encoding="utf-8",newline="\n")
print("OK no link calls")
