#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
orig=t
old78='nr==0x78ull){ g_lx_result=0; }'
new78=('nr==0x78ull){ void** pbase=(void**)(uintptr_t)g_lx_a2; uint64_t* psize=(uint64_t*)(uintptr_t)g_lx_a4;'
' uint32_t np=(uint32_t)g_lx_a5; uint32_t* oldp=g_lx_guest_rsp?(uint32_t*)(uintptr_t)*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x28ull):0;'
' if(oldp&&(uint64_t)(uintptr_t)oldp>=0x1000ull) *oldp=0x40u;'
' if(pbase&&(uint64_t)(uintptr_t)pbase>=0x1000ull&&*pbase){ uint64_t b=(uint64_t)(uintptr_t)*pbase&~0xfffull; *pbase=(void*)(uintptr_t)b; }'
' if(psize&&(uint64_t)(uintptr_t)psize>=0x1000ull&&*psize){ *psize=(*psize+0xfffull)&~0xfffull; }'
' g_lx_result=0;'
' if(g_wine_test&&g_lx_ser){ static int pc=0; if(pc++<40){ const char* m="[R312-PROT np="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)np);'
' if(pbase&&(uint64_t)(uintptr_t)pbase>=0x1000ull){ const char* m2=" va="; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)(uintptr_t)*pbase); }'
' g_lx_ser(\']\'); } } }')
if old78 not in t:
    print("FAIL: 0x78 anchor"); sys.exit(1)
t=t.replace(old78,new78,1)
old50='nr==0xc3ull||nr==0xd9ull||nr==0xe6ull||nr==0xe5ull||nr==0x50ull||nr==0x34ull||nr==0x3aull||nr==0x28ull){ g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m="[R296-PE-OK nr="; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(\']\'); } }'
new50=('nr==0x50ull){ void** pbase=(void**)(uintptr_t)g_lx_a3; uint32_t* plcid=(uint32_t*)(uintptr_t)g_lx_a2; uint64_t* psz=(uint64_t*)(uintptr_t)g_lx_a4;'
' void* page=0; if(g_lx_api&&g_lx_api->sys_mmap) page=g_lx_api->sys_mmap(0,0x10000ull,3,0x22);'
' if(page&&(uint64_t)(uintptr_t)page>=0x1000ull){ uint8_t* d=(uint8_t*)page; for(uint32_t i=0;i<0x1000u;i++) d[i]=0;'
' if(pbase&&(uint64_t)(uintptr_t)pbase>=0x1000ull) *pbase=page;'
' if(plcid&&(uint64_t)(uintptr_t)plcid>=0x1000ull) *plcid=0x409u;'
' if(psz&&(uint64_t)(uintptr_t)psz>=0x1000ull) *psz=0x1000ull;'
' g_lx_result=0; if(g_lx_ser){const char* m="[R312-NLS base=";while(*m)g_lx_ser(*m++);lxhex((uint64_t)(uintptr_t)page);g_lx_ser(\']\');} }'
' else g_lx_result=0xC0000017ull; }'
' else if(nr==0xc3ull||nr==0xd9ull||nr==0xe6ull||nr==0xe5ull||nr==0x34ull||nr==0x3aull||nr==0x28ull){ g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m="[R296-PE-OK nr="; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(\']\'); } }')
if old50 not in t:
    print("FAIL: 0x50 anchor")
    i=t.find("nr==0x50ull")
    print(repr(t[i:i+200]) if i>=0 else "none")
    sys.exit(1)
t=t.replace(old50,new50,1)
if t==orig:
    print("FAIL: no change"); sys.exit(1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r312 protect+nls",p,"delta",len(t)-len(orig))
