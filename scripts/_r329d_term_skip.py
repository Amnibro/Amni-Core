#!/usr/bin/env python3
from pathlib import Path
import sys
p=Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old=(
' uint64_t nb=0x6ffffff40000ull; uint8_t* jp=(uint8_t*)(uintptr_t)(nb+0x3741full);'
' if(jp[0]==0x74u&&jp[1]==0x6fu){ uint64_t cr0u; __asm__ volatile("mov %%cr0,%0":"=r"(cr0u)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0u&~0x10000ull):"memory");'
' jp[0]=0x90u; jp[1]=0x90u; __asm__ volatile("mov %0,%%cr0"::"r"(cr0u):"memory");'
' if(g_lx_ser){const char* m="[R329-JE-NOP]";while(*m)g_lx_ser(*m++);} } }'
)
new=(
' uint64_t nb=0x6ffffff40000ull; uint8_t* jp=(uint8_t*)(uintptr_t)(nb+0x37490ull);'
' if(jp[0]==0x41u&&jp[1]==0xbfu){ uint64_t cr0u; __asm__ volatile("mov %%cr0,%0":"=r"(cr0u)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0u&~0x10000ull):"memory");'
' jp[0]=0xebu; jp[1]=0x30u; jp[2]=0x90u; jp[3]=0x90u; jp[4]=0x90u; jp[5]=0x90u;'
' __asm__ volatile("mov %0,%%cr0"::"r"(cr0u):"memory");'
' if(g_lx_ser){const char* m="[R329-SKIP-IMGFAIL]";while(*m)g_lx_ser(*m++);} } }'
)
if old not in t:
    print("FAIL find je-nop block"); sys.exit(1)
t=t.replace(old,new,1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK", t.count("R329-SKIP-IMGFAIL"))
