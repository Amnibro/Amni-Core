#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"efi_syscalls.c"
t=p.read_text(encoding="utf-8",errors="replace")
old="if(ip[0]==0x0f&&ip[1]==0x0b){ ip[0]=0x31;ip[1]=0xc0;ip[2]=0xc3;"
new=("if(ip[0]==0x0f&&ip[1]==0x0b){ uint64_t cr0u; __asm__ volatile(\"mov %%cr0,%0\":\"=r\"(cr0u)); "
"__asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0u&~0x10000ull):\"memory\"); ip[0]=0x31;ip[1]=0xc0;ip[2]=0xc3; "
"__asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0u):\"memory\");")
if old not in t:
    print("FAIL", t.find("R321-UD2RET")); sys.exit(1)
p.write_text(t.replace(old,new,1),encoding="utf-8",newline="\n")
print("OK efi WP")
