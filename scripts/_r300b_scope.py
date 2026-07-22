#!/usr/bin/env python3
import pathlib
p = pathlib.Path(__file__).resolve().parents[1] / "src" / "kernel" / "efi_syscalls.c"
t = p.read_text(encoding="utf-8", errors="replace")
i = t.find("int amni_map_phys")
old_pdpt = "        if (pdpt[i3]&0x80ull) { uint64_t hbase=pdpt[i3]&0x000FFFFFC0000000ull,hfl=pdpt[i3]&0xFFFull; efi_physical_address_t pdp=amni_cow_pool_page(); if(!pdp){rc=-1;break;} uint64_t* npd=(uint64_t*)(uintptr_t)pdp; for(int ii=0;ii<512;ii++) npd[ii]=(hbase+(uint64_t)ii*0x200000ull)|((hfl&~0x80ull)|0x80ull|7ull); pdpt[i3]=(pdp&0x000FFFFFFFFFF000ull)|7ull; }"
new_pdpt = "        if (pdpt[i3]&0x80ull) { rc=-1; break; }"
old_pde = "            } else { uint64_t hbase=pd[i2]&0x000FFFFFFFE00000ull,hfl=pd[i2]&0xFFFull; efi_physical_address_t ptp=amni_cow_pool_page(); if(!ptp){rc=-1;break;} uint64_t* npt=(uint64_t*)(uintptr_t)ptp; for(int ii=0;ii<512;ii++) npt[ii]=(hbase+(uint64_t)ii*0x1000ull)|((hfl&~0x80ull)|7ull); pd[i2]=(ptp&0x000FFFFFFFFFF000ull)|7ull; }"
new_pde = "            } else { rc=-1; break; }"
j = t.find(old_pdpt, i)
print("pdpt", j)
if j > 0:
    t = t[:j] + new_pdpt + t[j + len(old_pdpt) :]
    print("reverted pdpt")
j = t.find(old_pde, i)
print("pde", j)
if j > 0:
    t = t[:j] + new_pde + t[j + len(old_pde) :]
    print("reverted pde")
force_fn = r'''static int amni_map_phys_force(uint64_t va,uint64_t phys,uint64_t pages){if(!g_syscall_ctx||!g_syscall_ctx->bs||!pages)return -1;uint64_t cr3,cr0;__asm__ volatile("mov %%cr3,%0":"=r"(cr3));__asm__ volatile("mov %%cr0,%0":"=r"(cr0));__asm__ volatile("mov %0,%%cr0"::"r"(cr0&~0x10000ull):"memory");uint64_t* pml4=(uint64_t*)(uintptr_t)(cr3&0x000FFFFFFFFFF000ull);int rc=0;for(uint64_t p=0;p<pages;p++){uint64_t v=va+p*0x1000ull,ph=phys+p*0x1000ull;uint64_t i4=(v>>39)&0x1ff,i3=(v>>30)&0x1ff,i2=(v>>21)&0x1ff,i1=(v>>12)&0x1ff;if(!(pml4[i4]&1)){efi_physical_address_t t=amni_cow_pool_page();if(!t){rc=-1;break;}memset((void*)(uintptr_t)t,0,4096);pml4[i4]=(t&0x000FFFFFFFFFF000ull)|7ull;}uint64_t* pdpt=(uint64_t*)(uintptr_t)(pml4[i4]&0x000FFFFFFFFFF000ull);if((pdpt[i3]&1)&&(pdpt[i3]&0x80ull)){uint64_t hbase=pdpt[i3]&0x000FFFFFC0000000ull,hfl=pdpt[i3]&0xFFFull;efi_physical_address_t pdp=amni_cow_pool_page();if(!pdp){rc=-1;break;}uint64_t* npd=(uint64_t*)(uintptr_t)pdp;for(int ii=0;ii<512;ii++)npd[ii]=(hbase+(uint64_t)ii*0x200000ull)|((hfl&~0x80ull)|0x80ull|7ull);pdpt[i3]=(pdp&0x000FFFFFFFFFF000ull)|7ull;}if(!(pdpt[i3]&1)){efi_physical_address_t t=amni_cow_pool_page();if(!t){rc=-1;break;}memset((void*)(uintptr_t)t,0,4096);pdpt[i3]=(t&0x000FFFFFFFFFF000ull)|7ull;}uint64_t* pd=(uint64_t*)(uintptr_t)(pdpt[i3]&0x000FFFFFFFFFF000ull);if((pd[i2]&1)&&(pd[i2]&0x80ull)){uint64_t hbase=pd[i2]&0x000FFFFFFFE00000ull,hfl=pd[i2]&0xFFFull;efi_physical_address_t ptp=amni_cow_pool_page();if(!ptp){rc=-1;break;}uint64_t* npt=(uint64_t*)(uintptr_t)ptp;for(int ii=0;ii<512;ii++)npt[ii]=(hbase+(uint64_t)ii*0x1000ull)|((hfl&~0x80ull)|7ull);pd[i2]=(ptp&0x000FFFFFFFFFF000ull)|7ull;}if(!(pd[i2]&1)){efi_physical_address_t t=amni_cow_pool_page();if(!t){rc=-1;break;}memset((void*)(uintptr_t)t,0,4096);pd[i2]=(t&0x000FFFFFFFFFF000ull)|7ull;}uint64_t* pt=(uint64_t*)(uintptr_t)(pd[i2]&0x000FFFFFFFFFF000ull);pt[i1]=(ph&0x000FFFFFFFFFF000ull)|7ull;__asm__ volatile("invlpg (%0)"::"r"(v):"memory");}__asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");return rc;}
'''
if "amni_map_phys_force" not in t:
    ins = t.find("static void* efi_sys_mmap_impl")
    t = t[:ins] + force_fn + t[ins:]
    print("inserted force")
else:
    print("force already present")
# replace LOFORCE block: FIXED-only with force
marker = "R300-LOFORCE"
k = t.find(marker)
if k < 0:
    print("no LOFORCE marker")
else:
    # find start of the wine_test LOFREE block
    start = t.rfind("{ extern int g_wine_test; if(g_wine_test&&len>0&&len<=0x4000000ull)", 0, k)
    # find end: }}}} after the block - count carefully from start
    end = t.find("if (amni_cr3_is_ppvm())", start)
    print("block", start, end)
    if start > 0 and end > start:
        new_block = (
            "{ extern int g_wine_test; if(g_wine_test&&len>0&&len<=0x4000000ull&&addr&&((flags&0x10)||(flags&0x100000))){"
            "uint64_t want=(len+0xffffull)&~0xffffull; uint64_t va=((uint64_t)(uintptr_t)addr)&~0xffffull;"
            "if(va>=0x200000ull&&va+want<=0x70000000ull){ uint64_t pg=want/4096;"
            "extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pg*0x1000ull;"
            "if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ int mr=amni_map_phys(va,pp,pg); if(mr!=0) mr=amni_map_phys_force(va,pp,pg);"
            "if(mr==0){ g_ws_pool_cur=pp+ln; memset((void*)(uintptr_t)va,0,(size_t)ln);"
            "if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int lf=0;if(lf++<80){const char* m=\"[R300-LOFORCE va=\";"
            "for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);"
            "g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}}"
            "return (void*)(uintptr_t)va; }"
            "if((flags&0x100000)&&prot==0) return (void*)(intptr_t)-17; }}}}"
        )
        t = t[:start] + new_block + t[end:]
        print("replaced LOFORCE block")
p.write_text(t, encoding="utf-8")
print("done, R300=", t.count("R300-LOFORCE"), "force=", t.count("amni_map_phys_force"))
