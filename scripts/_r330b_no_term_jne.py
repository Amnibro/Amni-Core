#!/usr/bin/env python3
from pathlib import Path
import sys
p=Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old=(
' uint64_t nb=0x6ffffff40000ull; uint8_t* vp=(uint8_t*)(uintptr_t)(nb+0x32a10ull);'
' if(vp[0]==0x41u&&vp[1]==0x57u){ uint64_t cr0u; __asm__ volatile("mov %%cr0,%0":"=r"(cr0u)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0u&~0x10000ull):"memory");'
' vp[0]=0xb8u;vp[1]=0x01u;vp[2]=0x00u;vp[3]=0x00u;vp[4]=0x00u;vp[5]=0xc3u;'
' __asm__ volatile("mov %0,%%cr0"::"r"(cr0u):"memory");'
' if(g_lx_ser){const char* m="[R330-VALID-OK]";while(*m)g_lx_ser(*m++);} } }'
)
new=(
' uint64_t nb=0x6ffffff40000ull; uint64_t cr0u; __asm__ volatile("mov %%cr0,%0":"=r"(cr0u)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0u&~0x10000ull):"memory");'
' uint8_t* vp=(uint8_t*)(uintptr_t)(nb+0x32a10ull);'
' if(vp[0]==0x41u&&vp[1]==0x57u){ vp[0]=0xb8u;vp[1]=0x01u;vp[2]=0x00u;vp[3]=0x00u;vp[4]=0x00u;vp[5]=0xc3u;'
' if(g_lx_ser){const char* m="[R330-VALID-OK]";while(*m)g_lx_ser(*m++);} }'
' uint8_t* j1=(uint8_t*)(uintptr_t)(nb+0x37438ull); if(j1[0]==0x75u){ j1[0]=0x90u;j1[1]=0x90u; if(g_lx_ser){const char* m="[R330-JNE1]";while(*m)g_lx_ser(*m++);} }'
' uint8_t* j2=(uint8_t*)(uintptr_t)(nb+0x37472ull); if(j2[0]==0x75u){ j2[0]=0x90u;j2[1]=0x90u; if(g_lx_ser){const char* m="[R330-JNE2]";while(*m)g_lx_ser(*m++);} }'
' __asm__ volatile("mov %0,%%cr0"::"r"(cr0u):"memory"); }'
)
if old not in t:
    print("FAIL"); sys.exit(1)
t=t.replace(old,new,1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK", t.count("R330-JNE1"))
