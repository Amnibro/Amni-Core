#!/usr/bin/env python3
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
p=root/"src"/"kernel"/"efi_syscalls.c"
t=p.read_text(encoding="utf-8",errors="replace")
old=(
"if(g_wine_test&&rip>=0x60000000000ull&&rip<0x800000000000ull){ uint8_t* ip=(uint8_t*)(uintptr_t)rip; "
"if(ip[0]==0x0f&&ip[1]==0x0b){ uint64_t cr0u; __asm__ volatile(\"mov %%cr0,%0\":\"=r\"(cr0u)); "
"__asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0u&~0x10000ull):\"memory\"); "
"ip[0]=0x31;ip[1]=0xc0;ip[2]=0xc3; __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0u):\"memory\"); "
"if(sp){static int us=0;if(us++<40){const char* m=\"[R323-UD-RET0 rip=\";while(*m)sp(*m++);"
"const char* hx=\"0123456789abcdef\";for(int z=44;z>=0;z-=4)sp(hx[(rip>>z)&0xf]);sp(']');}} return rip; } }"
)
new=(
"if(g_wine_test&&rip>=0x60000000000ull&&rip<0x800000000000ull){ uint8_t* ip=(uint8_t*)(uintptr_t)rip; "
"if(ip[0]==0x0f&&ip[1]==0x0b){ uint64_t cr0u; __asm__ volatile(\"mov %%cr0,%0\":\"=r\"(cr0u)); "
"__asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0u&~0x10000ull):\"memory\"); "
"ip[0]=0x90;ip[1]=0x90; g_ud_done=0; __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0u):\"memory\"); "
"if(sp){static int us=0;if(us++<40){const char* m=\"[R328-UD-NOP rip=\";while(*m)sp(*m++);"
"const char* hx=\"0123456789abcdef\";for(int z=44;z>=0;z-=4)sp(hx[(rip>>z)&0xf]);sp(']');}} return rip; } }"
)
if old not in t:
    print("FAIL ud"); i=t.find("R323-UD-RET0"); print(repr(t[max(0,i-120):i+80]) if i>=0 else "none"); sys.exit(1)
t=t.replace(old,new,1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK ud", t.count("R328-UD-NOP"))
p2=root/"src"/"kernel"/"linuxabi.c"
t2=p2.read_text(encoding="utf-8",errors="replace")
o2="else if(cls==0x25u||cls==37u){ uint32_t need=64u; if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=need){"
n2="else if(cls==0x25u||cls==37u){ uint32_t need=0x40u; if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=need){"
if o2 not in t2:
    print("FAIL qip"); sys.exit(1)
t2=t2.replace(o2,n2,1)
t2=t2.replace("[R325-QIP-IMG]","[R328-QIP-IMG]",1)
t2=t2.replace("[R325-QIP-IMG-LEN]","[R328-QIP-IMG-LEN]",1)
p2.write_text(t2,encoding="utf-8",newline="\n")
print("OK qip", t2.count("R328-QIP"))
