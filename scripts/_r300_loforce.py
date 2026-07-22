#!/usr/bin/env python3
import pathlib
p = pathlib.Path(__file__).resolve().parents[1] / "src" / "kernel" / "efi_syscalls.c"
t = p.read_text(encoding="utf-8", errors="replace")
old_pdpt = "        if (pdpt[i3]&0x80ull) { rc=-1; break; }\n        uint64_t* pd=(uint64_t*)(uintptr_t)(pdpt[i3]&0x000FFFFFFFFFF000ull);\n        int pdwasabsent=!(pd[i2]&1);"
new_pdpt = "        if (pdpt[i3]&0x80ull) { uint64_t hbase=pdpt[i3]&0x000FFFFFC0000000ull,hfl=pdpt[i3]&0xFFFull; efi_physical_address_t pdp=amni_cow_pool_page(); if(!pdp){rc=-1;break;} uint64_t* npd=(uint64_t*)(uintptr_t)pdp; for(int ii=0;ii<512;ii++) npd[ii]=(hbase+(uint64_t)ii*0x200000ull)|((hfl&~0x80ull)|0x80ull|7ull); pdpt[i3]=(pdp&0x000FFFFFFFFFF000ull)|7ull; }\n        uint64_t* pd=(uint64_t*)(uintptr_t)(pdpt[i3]&0x000FFFFFFFFFF000ull);\n        int pdwasabsent=!(pd[i2]&1);"
old_pde = "            } else { rc=-1; break; }\n        }\n        uint64_t* pt=(uint64_t*)(uintptr_t)(pd[i2]&0x000FFFFFFFFFF000ull);\n        pt[i1]=(ph&0x000FFFFFFFFFF000ull)|7ull;"
new_pde = "            } else { uint64_t hbase=pd[i2]&0x000FFFFFFFE00000ull,hfl=pd[i2]&0xFFFull; efi_physical_address_t ptp=amni_cow_pool_page(); if(!ptp){rc=-1;break;} uint64_t* npt=(uint64_t*)(uintptr_t)ptp; for(int ii=0;ii<512;ii++) npt[ii]=(hbase+(uint64_t)ii*0x1000ull)|((hfl&~0x80ull)|7ull); pd[i2]=(ptp&0x000FFFFFFFFFF000ull)|7ull; }\n        }\n        uint64_t* pt=(uint64_t*)(uintptr_t)(pd[i2]&0x000FFFFFFFFFF000ull);\n        pt[i1]=(ph&0x000FFFFFFFFFF000ull)|7ull;"
old_lo = '{ extern int g_wine_test; if(g_wine_test&&len>0&&len<=0x4000000ull){ static uint64_t s_lo=0x200000ull; uint64_t want=(len+0xffffull)&~0xffffull; int fixed=((flags&0x10)||(flags&0x100000)); uint64_t va=0; if(addr){ va=((uint64_t)(uintptr_t)addr)&~0xffffull; if(va<0x10000ull||va+want>0x70000000ull) va=0; } else { va=(s_lo+0xffffull)&~0xffffull; if(va+want>=0x70000000ull) va=0; } if(va){ uint64_t pg=want/4096; extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pg*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ int mr=amni_map_phys(va,pp,pg); if(mr==0){ g_ws_pool_cur=pp+ln; memset((void*)(uintptr_t)va,0,(size_t)ln); if(!addr) s_lo=va+want; if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R299-LOFREE va=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}g_syscall_ctx->ser_putc(\']\');} return (void*)(uintptr_t)va; } if(fixed&&(flags&0x100000)) return (void*)(intptr_t)-17; }}}}'
new_lo = '{ extern int g_wine_test; if(g_wine_test&&len>0&&len<=0x4000000ull){ static uint64_t s_lo=0x200000ull; uint64_t want=(len+0xffffull)&~0xffffull; int fixed=((flags&0x10)||(flags&0x100000)); uint64_t va=0; if(addr){ va=((uint64_t)(uintptr_t)addr)&~0xffffull; if(va<0x200000ull||va+want>0x70000000ull) va=0; } else { va=(s_lo+0xffffull)&~0xffffull; if(va+want>=0x70000000ull) va=0; } if(va){ uint64_t pg=want/4096; extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pg*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ int mr=amni_map_phys(va,pp,pg); if(mr==0){ g_ws_pool_cur=pp+ln; memset((void*)(uintptr_t)va,0,(size_t)ln); if(!addr) s_lo=va+want; if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int lf=0;if(lf++<80){const char* m="[R300-LOFORCE va=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?\'0\'+d:\'a\'+d-10));}g_syscall_ctx->ser_putc(\']\');}} return (void*)(uintptr_t)va; } if(fixed&&(flags&0x100000)&&prot==0) return (void*)(intptr_t)-17; }}}}'
n = 0
if old_pdpt not in t:
    print("FAIL: pdpt pattern missing")
else:
    # only first occurrence in amni_map_phys
    i = t.find("int amni_map_phys")
    j = t.find(old_pdpt, i)
    if j < 0:
        print("FAIL: pdpt not after map_phys")
    else:
        t = t[:j] + new_pdpt + t[j + len(old_pdpt):]
        n += 1
        print("OK: pdpt force-split")
if old_pde not in t:
    print("FAIL: pde pattern missing")
else:
    i = t.find("int amni_map_phys")
    j = t.find(old_pde, i)
    if j < 0:
        print("FAIL: pde not after map_phys")
    else:
        t = t[:j] + new_pde + t[j + len(old_pde):]
        n += 1
        print("OK: pde force-split")
if old_lo not in t:
    print("FAIL: lofree pattern missing")
    # help debug
    k = t.find("R299-LOFREE")
    print("R299-LOFREE at", k)
    if k > 0:
        print(repr(t[k - 400 : k + 400]))
else:
    t = t.replace(old_lo, new_lo, 1)
    n += 1
    print("OK: LOFREE -> R300-LOFORCE")
# amni_cow_pool_page is declared static later - need forward decl near map_phys
if "static uint64_t amni_cow_pool_page(void);" not in t[: t.find("int amni_map_phys") + 50]:
    # check existing forward decl
    if t.find("static uint64_t amni_cow_pool_page(void);") < t.find("int amni_map_phys"):
        print("OK: cow_pool already forward-decl")
    else:
        ins = "static uint64_t amni_cow_pool_page(void);\n"
        i = t.find("int amni_map_phys")
        t = t[:i] + ins + t[i:]
        n += 1
        print("OK: forward-decl cow_pool")
p.write_text(t, encoding="utf-8")
print("patches applied:", n)
