#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old=('else if(nr==0xe0ull){ uint64_t ub=g_lx_a2; if(g_lx_nls_base&&ub&&(ub==g_lx_nls_base||(ub>=g_lx_nls_base&&ub<g_lx_nls_base+g_lx_nls_sz))){ g_lx_result=0; { uint64_t nb=0x6ffffff40000ull; uint8_t* np=(uint8_t*)(uintptr_t)nb; if(np[0]==\'M\'&&np[1]==\'Z\'){ uint64_t cr0; __asm__ volatile("mov %%cr0,%0":"=r"(cr0)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0&~0x10000ull):"memory"); *(uint64_t*)(void*)(np+0x99970ull)=g_lx_nls_base; *(uint32_t*)(void*)(np+0x99968ull)=0x409u; if(g_lx_nls_sz)*(uint32_t*)(void*)(np+0x9996cull)=(uint32_t)g_lx_nls_sz; __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory"); } } if(g_lx_ser){const char* m="[R321c-NLS-KEEP]";while(*m)g_lx_ser(*m++);} } else { lx_pem_del(ub); if(g_lx_api&&g_lx_api->sys_munmap&&ub>=0x10000ull) g_lx_api->sys_munmap((void*)(uintptr_t)ub,0x1000ull); g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m="[R298-UNMAP base="; while(*m)g_lx_ser(*m++); lxhex(ub); g_lx_ser(\']\'); } } }')
new=('else if(nr==0xe0ull){ uint64_t ub=g_lx_a2; uint64_t ub1=g_lx_a3; if(g_lx_ser){const char* m="[R322-UNMAP ub=";while(*m)g_lx_ser(*m++);lxhex(ub);const char* m2=" a3=";while(*m2)g_lx_ser(*m2++);lxhex(ub1);const char* m3=" nls=";while(*m3)g_lx_ser(*m3++);lxhex(g_lx_nls_base);g_lx_ser(\']\');} if(g_lx_nls_base&&ub&&(ub==g_lx_nls_base||(ub>=g_lx_nls_base&&ub<g_lx_nls_base+((g_lx_nls_sz+0xfffull)&~0xfffull)))){ g_lx_result=0; { uint64_t nb=0x6ffffff40000ull; uint8_t* np=(uint8_t*)(uintptr_t)nb; if(np[0]==\'M\'&&np[1]==\'Z\'){ uint64_t cr0; __asm__ volatile("mov %%cr0,%0":"=r"(cr0)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0&~0x10000ull):"memory"); *(uint64_t*)(void*)(np+0x99970ull)=g_lx_nls_base; *(uint32_t*)(void*)(np+0x99968ull)=0x409u; if(g_lx_nls_sz)*(uint32_t*)(void*)(np+0x9996cull)=(uint32_t)g_lx_nls_sz; __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory"); } } if(g_lx_ser){const char* m="[R322-NLS-KEEP]";while(*m)g_lx_ser(*m++);} } else { lx_pem_del(ub); if(g_lx_api&&g_lx_api->sys_munmap&&ub>=0x10000ull){ uint64_t usz=0x1000ull; if(ub==0x140000000ull) usz=0x7b000ull; g_lx_api->sys_munmap((void*)(uintptr_t)ub,usz); } g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m="[R298-UNMAP base="; while(*m)g_lx_ser(*m++); lxhex(ub); g_lx_ser(\']\'); } } }')
if old not in t:
    print("FAIL e0 block"); i=t.find("nr==0xe0ull"); print(repr(t[i:i+200]) if i>=0 else None); sys.exit(1)
t=t.replace(old,new,1)
# REVERT ud2 soft patch - restore intentional raise visibility; keep WP-safe BSS0 only without xor-ret
old_ud=('{ uint8_t* bp=(uint8_t*)(uintptr_t)c; uint64_t cr0b; __asm__ volatile("mov %%cr0,%0":"=r"(cr0b)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0b&~0x10000ull):"memory"); for(uint64_t zi=0x98000ull;zi<0x9b510ull;zi++) bp[zi]=0; '
'{ uint8_t* ud=bp+0x6e6b8ull; if(ud[0]==0x0f&&ud[1]==0x0b){ ud[0]=0x31;ud[1]=0xc0;ud[2]=0xc3; } } '
'__asm__ volatile("mov %0,%%cr0"::"r"(cr0b):"memory"); '
'if(g_lx_ser){const char* m2="[R317b-BSS0]";while(*m2)g_lx_ser(*m2++);const char* m3="[R321-UD2RET]";while(*m3)g_lx_ser(*m3++);} }')
new_ud=('{ uint8_t* bp=(uint8_t*)(uintptr_t)c; uint64_t cr0b; __asm__ volatile("mov %%cr0,%0":"=r"(cr0b)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0b&~0x10000ull):"memory"); for(uint64_t zi=0x98000ull;zi<0x9b510ull;zi++) bp[zi]=0; __asm__ volatile("mov %0,%%cr0"::"r"(cr0b):"memory"); if(g_lx_ser){const char* m2="[R317b-BSS0]";while(*m2)g_lx_ser(*m2++);} }')
if old_ud not in t:
    print("WARN ud revert block", t.find("R321-UD2RET"))
else:
    t=t.replace(old_ud,new_ud,1)
    print("OK revert alias UD2RET")
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r322 unmap diag")
# efi: restore UD-SKIP (not patch-to-ret) so we don't corrupt noreturn raise
esc=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"efi_syscalls.c"
te=esc.read_text(encoding="utf-8",errors="replace")
old_e=('if(ip[0]==0x0f&&ip[1]==0x0b){ uint64_t cr0u; __asm__ volatile("mov %%cr0,%0":"=r"(cr0u)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0u&~0x10000ull):"memory"); ip[0]=0x31;ip[1]=0xc0;ip[2]=0xc3; __asm__ volatile("mov %0,%%cr0"::"r"(cr0u):"memory"); if(sp){static int us=0;if(us++<40){const char* m="[R321-UD2RET rip=";while(*m)sp(*m++);const char* hx="0123456789abcdef";for(int z=44;z>=0;z-=4)sp(hx[(rip>>z)&0xf]);sp(\']\');}} return rip; }')
new_e=('if(ip[0]==0x0f&&ip[1]==0x0b){ if(sp){static int us=0;if(us++<40){const char* m="[R322-UD-SKIP rip=";while(*m)sp(*m++);const char* hx="0123456789abcdef";for(int z=44;z>=0;z-=4)sp(hx[(rip>>z)&0xf]);sp(\']\');}} return rip+2ull; }')
if old_e not in te:
    print("WARN efi ud", te.find("R321-UD2RET"), te.find("R316-UD-SKIP"))
else:
    te=te.replace(old_e,new_e,1)
    esc.write_text(te,encoding="utf-8",newline="\n")
    print("OK efi UD-SKIP restore")
