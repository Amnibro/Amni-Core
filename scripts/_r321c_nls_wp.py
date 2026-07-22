#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
# NLSGLOB seed block
old=(' { uint64_t nb=0x6ffffff40000ull; uint8_t* np=(uint8_t*)(uintptr_t)nb; if(np[0]==\'M\'&&np[1]==\'Z\'){ *(uint64_t*)(void*)(np+0x99970ull)=(uint64_t)(uintptr_t)page; *(uint32_t*)(void*)(np+0x99968ull)=0x409u; if(ssz)*(uint32_t*)(void*)(np+0x9996cull)=(uint32_t)ssz; if(g_lx_ser){const char* m3="[R317c-NLSGLOB]";while(*m3)g_lx_ser(*m3++);} } }')
new=(' { uint64_t nb=0x6ffffff40000ull; uint8_t* np=(uint8_t*)(uintptr_t)nb; if(np[0]==\'M\'&&np[1]==\'Z\'){ uint64_t cr0; __asm__ volatile("mov %%cr0,%0":"=r"(cr0)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0&~0x10000ull):"memory"); *(uint64_t*)(void*)(np+0x99970ull)=(uint64_t)(uintptr_t)page; *(uint32_t*)(void*)(np+0x99968ull)=0x409u; if(ssz)*(uint32_t*)(void*)(np+0x9996cull)=(uint32_t)ssz; __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory"); if(g_lx_ser){const char* m3="[R317c-NLSGLOB]";while(*m3)g_lx_ser(*m3++);} } }')
if old not in t:
    print("FAIL NLSGLOB"); i=t.find("R317c-NLSGLOB"); print(repr(t[i-200:i+50]) if i>=0 else None); sys.exit(1)
t=t.replace(old,new,1)
old2=('if(g_lx_nls_base&&ub&&(ub==g_lx_nls_base||(ub>=g_lx_nls_base&&ub<g_lx_nls_base+g_lx_nls_sz))){ g_lx_result=0; { uint64_t nb=0x6ffffff40000ull; uint8_t* np=(uint8_t*)(uintptr_t)nb; if(np[0]==\'M\'&&np[1]==\'Z\'){ *(uint64_t*)(void*)(np+0x99970ull)=g_lx_nls_base; *(uint32_t*)(void*)(np+0x99968ull)=0x409u; if(g_lx_nls_sz)*(uint32_t*)(void*)(np+0x9996cull)=(uint32_t)g_lx_nls_sz; } } if(g_lx_ser){const char* m="[R318-NLS-KEEP]";while(*m)g_lx_ser(*m++);} }')
new2=('if(g_lx_nls_base&&ub&&(ub==g_lx_nls_base||(ub>=g_lx_nls_base&&ub<g_lx_nls_base+g_lx_nls_sz))){ g_lx_result=0; { uint64_t nb=0x6ffffff40000ull; uint8_t* np=(uint8_t*)(uintptr_t)nb; if(np[0]==\'M\'&&np[1]==\'Z\'){ uint64_t cr0; __asm__ volatile("mov %%cr0,%0":"=r"(cr0)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0&~0x10000ull):"memory"); *(uint64_t*)(void*)(np+0x99970ull)=g_lx_nls_base; *(uint32_t*)(void*)(np+0x99968ull)=0x409u; if(g_lx_nls_sz)*(uint32_t*)(void*)(np+0x9996cull)=(uint32_t)g_lx_nls_sz; __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory"); } } if(g_lx_ser){const char* m="[R321c-NLS-KEEP]";while(*m)g_lx_ser(*m++);} }')
if old2 not in t:
    print("FAIL KEEP"); i=t.find("R318-NLS-KEEP"); print(repr(t[i-250:i+80]) if i>=0 else None); sys.exit(1)
t=t.replace(old2,new2,1)
# BSS0 + ud2 patch also need WP off for writes
old3=('{ uint8_t* bp=(uint8_t*)(uintptr_t)c; for(uint64_t zi=0x98000ull;zi<0x9b510ull;zi++) bp[zi]=0; '
'if(g_lx_ser){const char* m2="[R317b-BSS0]";while(*m2)g_lx_ser(*m2++);}'
' { uint8_t* ud=bp+0x6e6b8ull; if(ud[0]==0x0f&&ud[1]==0x0b){ ud[0]=0x31;ud[1]=0xc0;ud[2]=0xc3; '
'if(g_lx_ser){const char* m3="[R321-UD2RET]";while(*m3)g_lx_ser(*m3++);} } } }')
new3=('{ uint8_t* bp=(uint8_t*)(uintptr_t)c; uint64_t cr0b; __asm__ volatile("mov %%cr0,%0":"=r"(cr0b)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0b&~0x10000ull):"memory"); for(uint64_t zi=0x98000ull;zi<0x9b510ull;zi++) bp[zi]=0; '
'{ uint8_t* ud=bp+0x6e6b8ull; if(ud[0]==0x0f&&ud[1]==0x0b){ ud[0]=0x31;ud[1]=0xc0;ud[2]=0xc3; } } '
'__asm__ volatile("mov %0,%%cr0"::"r"(cr0b):"memory"); '
'if(g_lx_ser){const char* m2="[R317b-BSS0]";while(*m2)g_lx_ser(*m2++);const char* m3="[R321-UD2RET]";while(*m3)g_lx_ser(*m3++);} }')
if old3 not in t:
    print("WARN BSS0 block", t.find("R321-UD2RET"))
else:
    t=t.replace(old3,new3,1)
    print("OK BSS0 WP")
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r321c NLS WP")
