#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"efi_syscalls.c"
t=p.read_text(encoding="utf-8",errors="replace")
old='if(ip[0]==0x0f&&ip[1]==0x0b){ if(sp){static int us=0;if(us++<40){const char* m="[R322-UD-SKIP rip=";while(*m)sp(*m++);const char* hx="0123456789abcdef";for(int z=44;z>=0;z-=4)sp(hx[(rip>>z)&0xf]);sp(\']\');}} return rip+2ull; }'
new=('if(ip[0]==0x0f&&ip[1]==0x0b){ uint64_t cr0u; __asm__ volatile("mov %%cr0,%0":"=r"(cr0u)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0u&~0x10000ull):"memory");'
' ip[0]=0x31;ip[1]=0xc0;ip[2]=0xc3; __asm__ volatile("mov %0,%%cr0"::"r"(cr0u):"memory");'
' if(sp){static int us=0;if(us++<40){const char* m="[R323-UD-RET0 rip=";while(*m)sp(*m++);const char* hx="0123456789abcdef";for(int z=44;z>=0;z-=4)sp(hx[(rip>>z)&0xf]);sp(\']\');}} return rip; }')
if old not in t:
    print("FAIL", t.find("R322-UD-SKIP")); sys.exit(1)
p.write_text(t.replace(old,new,1),encoding="utf-8",newline="\n")
print("OK r323b UD-RET0")
