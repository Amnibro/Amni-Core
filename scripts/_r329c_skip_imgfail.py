#!/usr/bin/env python3
from pathlib import Path
import sys
p=Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
needle='if(g_lx_ser){const char* m="[R329-QIP-IMG]";while(*m)g_lx_ser(*m++);}'
if needle not in t:
    print("FAIL img tag", t.find("R329-QIP-IMG")); sys.exit(1)
extra=(
' { uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0xC0000101u));'
' uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;'
' if(teb>=0x10000ull){ uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull); if(peb>=0x10000ull){ *(uint64_t*)(uintptr_t)(peb+0x10ull)=0x140000000ull; } }'
' uint64_t nb=0x6ffffff40000ull; uint8_t* jp=(uint8_t*)(uintptr_t)(nb+0x3741full);'
' if(jp[0]==0x74u&&jp[1]==0x6fu){ uint64_t cr0u; __asm__ volatile("mov %%cr0,%0":"=r"(cr0u)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0u&~0x10000ull):"memory");'
' jp[0]=0x90u; jp[1]=0x90u; __asm__ volatile("mov %0,%%cr0"::"r"(cr0u):"memory");'
' if(g_lx_ser){const char* m="[R329-JE-NOP]";while(*m)g_lx_ser(*m++);} } }'
)
t=t.replace(needle, needle+extra, 1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK", t.count("R329-JE-NOP"), t.count("R329-QIP-IMG"))
