#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
# insert helper after lx_pem_add
anchor="static int lx_pem_add(uint64_t b,uint64_t s){ for(int i=0;i<LX_PEM;i++) if(!g_lx_pem[i].used){ g_lx_pem[i].used=1; g_lx_pem[i].base=b; g_lx_pem[i].size=s; return i; } return -1; }"
helper=("static int lx_pem_add(uint64_t b,uint64_t s){ for(int i=0;i<LX_PEM;i++) if(!g_lx_pem[i].used){ g_lx_pem[i].used=1; g_lx_pem[i].base=b; g_lx_pem[i].size=s; return i; } return -1; }"
" static void lx_pe_priv_page(uint64_t va){ uint64_t p=va&~0xfffull; static uint8_t tmp[0x1000]; uint8_t* q=(uint8_t*)(uintptr_t)p; for(int i=0;i<0x1000;i++) tmp[i]=q[i]; if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap((void*)(uintptr_t)p,0x1000ull,3,0x32); if((uint64_t)(uintptr_t)r==p){ uint8_t* d=(uint8_t*)(uintptr_t)p; for(int i=0;i<0x1000;i++) d[i]=tmp[i]; } } }")
if anchor not in t:
    print("FAIL anchor"); sys.exit(1)
t=t.replace(anchor,helper,1)
# NLSGLOB: priv page then write without WP-off (page is RW private)
old_g=(" { uint64_t nb=0x6ffffff40000ull; uint8_t* np=(uint8_t*)(uintptr_t)nb; if(np[0]==\'M\'&&np[1]==\'Z\'){ uint64_t cr0; __asm__ volatile(\"mov %%cr0,%0\":\"=r\"(cr0)); __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0&~0x10000ull):\"memory\"); *(uint64_t*)(void*)(np+0x99970ull)=(uint64_t)(uintptr_t)page; *(uint32_t*)(void*)(np+0x99968ull)=0x409u; if(ssz)*(uint32_t*)(void*)(np+0x9996cull)=(uint32_t)ssz; __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0):\"memory\"); if(g_lx_ser){const char* m3=\"[R317c-NLSGLOB]\";while(*m3)g_lx_ser(*m3++);} } }")
new_g=(" { uint64_t nb=0x6ffffff40000ull; uint8_t* np=(uint8_t*)(uintptr_t)nb; if(np[0]==\'M\'&&np[1]==\'Z\'){ lx_pe_priv_page(nb+0x99970ull); *(uint64_t*)(void*)(np+0x99970ull)=(uint64_t)(uintptr_t)page; *(uint32_t*)(void*)(np+0x99968ull)=0x409u; if(ssz)*(uint32_t*)(void*)(np+0x9996cull)=(uint32_t)ssz; if(g_lx_ser){const char* m3=\"[R322-NLSGLOB]\";while(*m3)g_lx_ser(*m3++);} } }")
if old_g not in t:
    print("FAIL glob"); i=t.find("R317c-NLSGLOB"); print(repr(t[i-180:i+40]) if i>=0 else None); sys.exit(1)
t=t.replace(old_g,new_g,1)
# KEEP block with diag + priv
old_k=("if(g_lx_nls_base&&ub&&(ub==g_lx_nls_base||(ub>=g_lx_nls_base&&ub<g_lx_nls_base+g_lx_nls_sz))){ g_lx_result=0; { uint64_t nb=0x6ffffff40000ull; uint8_t* np=(uint8_t*)(uintptr_t)nb; if(np[0]==\'M\'&&np[1]==\'Z\'){ uint64_t cr0; __asm__ volatile(\"mov %%cr0,%0\":\"=r\"(cr0)); __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0&~0x10000ull):\"memory\"); *(uint64_t*)(void*)(np+0x99970ull)=g_lx_nls_base; *(uint32_t*)(void*)(np+0x99968ull)=0x409u; if(g_lx_nls_sz)*(uint32_t*)(void*)(np+0x9996cull)=(uint32_t)g_lx_nls_sz; __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0):\"memory\"); } } if(g_lx_ser){const char* m=\"[R321c-NLS-KEEP]\";while(*m)g_lx_ser(*m++);} }")
new_k=("if(g_lx_ser){const char* m=\"[R322-UNMAP ub=\";while(*m)g_lx_ser(*m++);lxhex(ub);const char* m2=\" nls=\";while(*m2)g_lx_ser(*m2++);lxhex(g_lx_nls_base);g_lx_ser(\']\');} if(g_lx_nls_base&&ub&&(ub==g_lx_nls_base||(ub>=g_lx_nls_base&&ub<g_lx_nls_base+((g_lx_nls_sz+0xfffull)&~0xfffull)))){ g_lx_result=0; { uint64_t nb=0x6ffffff40000ull; uint8_t* np=(uint8_t*)(uintptr_t)nb; if(np[0]==\'M\'&&np[1]==\'Z\'){ lx_pe_priv_page(nb+0x99970ull); *(uint64_t*)(void*)(np+0x99970ull)=g_lx_nls_base; *(uint32_t*)(void*)(np+0x99968ull)=0x409u; if(g_lx_nls_sz)*(uint32_t*)(void*)(np+0x9996cull)=(uint32_t)g_lx_nls_sz; } } if(g_lx_ser){const char* m=\"[R322-NLS-KEEP]\";while(*m)g_lx_ser(*m++);} }")
if old_k not in t:
    print("FAIL keep"); i=t.find("R321c-NLS-KEEP"); print(repr(t[i-200:i+40]) if i>=0 else None); sys.exit(1)
t=t.replace(old_k,new_k,1)
# BSS0: only zero via priv pages for .bss range (page by page) - avoid shared zero corruption
old_b=("{ uint8_t* bp=(uint8_t*)(uintptr_t)c; uint64_t cr0b; __asm__ volatile(\"mov %%cr0,%0\":\"=r\"(cr0b)); __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0b&~0x10000ull):\"memory\"); for(uint64_t zi=0x98000ull;zi<0x9b510ull;zi++) bp[zi]=0; "
"{ uint8_t* ud=bp+0x6e6b8ull; if(ud[0]==0x0f&&ud[1]==0x0b){ ud[0]=0x31;ud[1]=0xc0;ud[2]=0xc3; } } "
"__asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0b):\"memory\"); "
"if(g_lx_ser){const char* m2=\"[R317b-BSS0]\";while(*m2)g_lx_ser(*m2++);const char* m3=\"[R321-UD2RET]\";while(*m3)g_lx_ser(*m3++);} }")
# may already be without UD2RET if partial
old_b2=("{ uint8_t* bp=(uint8_t*)(uintptr_t)c; uint64_t cr0b; __asm__ volatile(\"mov %%cr0,%0\":\"=r\"(cr0b)); __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0b&~0x10000ull):\"memory\"); for(uint64_t zi=0x98000ull;zi<0x9b510ull;zi++) bp[zi]=0; __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0b):\"memory\"); if(g_lx_ser){const char* m2=\"[R317b-BSS0]\";while(*m2)g_lx_ser(*m2++);} }")
new_b=("{ uint8_t* bp=(uint8_t*)(uintptr_t)c; for(uint64_t zi=0x98000ull;zi<0x9b510ull;zi+=0x1000ull){ lx_pe_priv_page(c+zi); for(uint64_t j=0;j<0x1000ull&&zi+j<0x9b510ull;j++) bp[zi+j]=0; } if(g_lx_ser){const char* m2=\"[R322-BSS0]\";while(*m2)g_lx_ser(*m2++);} }")
if old_b in t:
    t=t.replace(old_b,new_b,1); print("OK BSS0 from ud2ret form")
elif old_b2 in t:
    t=t.replace(old_b2,new_b,1); print("OK BSS0 from wp form")
else:
    print("WARN BSS0", t.find("R317b-BSS0"), t.find("R321-UD2RET"), t.find("R322-BSS0"))
p.write_text(t,encoding="utf-8",newline="\n")
print("OK linuxabi r322")
# efi: restore simple UD-SKIP without code patch
esc=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"efi_syscalls.c"
te=esc.read_text(encoding="utf-8",errors="replace")
# find current ud2 handler fragment
import re
m=re.search(r'if\(ip\[0\]==0x0f&&ip\[1\]==0x0b\)\{[^}]+return rip[^;]+;', te)
if m:
    print("ud2 block found", m.group()[:120])
    te=te.replace(m.group(),'if(ip[0]==0x0f&&ip[1]==0x0b){ if(sp){static int us=0;if(us++<40){const char* m="[R322-UD-SKIP rip=";while(*m)sp(*m++);const char* hx="0123456789abcdef";for(int z=44;z>=0;z-=4)sp(hx[(rip>>z)&0xf]);sp(\']\');}} return rip+2ull; }',1)
    esc.write_text(te,encoding="utf-8",newline="\n")
    print("OK efi UD-SKIP")
else:
    print("WARN no ud2 block")
