#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
orig=t
# stash NLS base near pem helpers
if "g_lx_nls_base" not in t:
    old_pem="static int lx_pem_add(uint64_t b,uint64_t s)"
    # find actual
    i=t.find("static int lx_pem_add")
    if i<0:
        print("FAIL pem_add"); sys.exit(1)
    t=t[:i]+"static uint64_t g_lx_nls_base,g_lx_nls_sz;"+t[i:]
    print("OK nls stash globals")
# Fix QVM 0x9c
old_qvm=('nr==0x9cull){ uint64_t base=g_lx_a2; uint32_t cls=(uint32_t)g_lx_a4; uint8_t* buf=(uint8_t*)(uintptr_t)g_lx_a5; uint32_t len=g_lx_guest_rsp?*(uint32_t*)(uintptr_t)(g_lx_guest_rsp+0x28ull):0; if(cls==0u&&buf&&len>=48u){ for(uint32_t i=0;i<48;i++)buf[i]=0; *(uint64_t*)(void*)buf=base&~0xfffull; *(uint64_t*)(void*)(buf+8)=0x1000ull; *(uint32_t*)(void*)(buf+16)=0x1000u; *(uint32_t*)(void*)(buf+20)=0x02u; g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m="[R293-QVM]"; while(*m)g_lx_ser(*m++); } } else g_lx_result=0xC0000003ull; }')
new_qvm=('nr==0x9cull){ uint64_t base=g_lx_a2; uint32_t cls=(uint32_t)g_lx_a4; uint8_t* buf=(uint8_t*)(uintptr_t)g_lx_a5; uint32_t len=g_lx_guest_rsp?*(uint32_t*)(uintptr_t)(g_lx_guest_rsp+0x28ull):0;'
' if(cls==0u&&buf&&len>=48u){ for(uint32_t i=0;i<48&&i<len;i++)buf[i]=0;'
' uint64_t ba=base&~0xfffull; uint64_t rsz=0x1000ull; uint32_t prot=0x40u; uint32_t typ=0x20000u;'
' int pi=lx_pem_find(ba?ba:base); if(pi>=0){ ba=g_lx_pem[pi].base; rsz=g_lx_pem[pi].size; prot=0x40u; typ=0x1000000u; }'
' else if(g_lx_nls_base&&base>=g_lx_nls_base&&base<g_lx_nls_base+g_lx_nls_sz){ ba=g_lx_nls_base; rsz=g_lx_nls_sz?g_lx_nls_sz:0x1000ull; prot=0x02u; typ=0x40000u; }'
' *(uint64_t*)(void*)buf=ba; *(uint64_t*)(void*)(buf+8)=ba; *(uint32_t*)(void*)(buf+16)=prot;'
' *(uint64_t*)(void*)(buf+24)=rsz; *(uint32_t*)(void*)(buf+32)=0x1000u; *(uint32_t*)(void*)(buf+36)=prot; *(uint32_t*)(void*)(buf+40)=typ;'
' g_lx_result=0; if(g_wine_test&&g_lx_ser){ static int qc=0; if(qc++<30){ const char* m="[R314-QVM ba="; while(*m)g_lx_ser(*m++); lxhex(ba); const char* m2=" sz="; while(*m2)g_lx_ser(*m2++); lxhex(rsz); const char* m3=" ty="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)typ); g_lx_ser(\']\'); } } }'
' else g_lx_result=0xC0000003ull; }')
if old_qvm not in t:
    print("FAIL qvm"); i=t.find("nr==0x9cull"); print(repr(t[i:i+200]) if i>=0 else None); sys.exit(1)
t=t.replace(old_qvm,new_qvm,1)
print("OK QVM")
# Stash NLS base on success path - find R312b-NLS
old_nls='g_lx_result=0; if(g_lx_ser){const char* m="[R312b-NLS base=";while(*m)g_lx_ser(*m++);lxhex((uint64_t)(uintptr_t)page);const char* m2=" sz=";while(*m2)g_lx_ser(*m2++);lxhex(ssz?(uint64_t)ssz:0ull);g_lx_ser(\']\');}'
new_nls='g_lx_nls_base=(uint64_t)(uintptr_t)page; g_lx_nls_sz=ssz?(uint64_t)ssz:want; g_lx_result=0; if(g_lx_ser){const char* m="[R312b-NLS base=";while(*m)g_lx_ser(*m++);lxhex((uint64_t)(uintptr_t)page);const char* m2=" sz=";while(*m2)g_lx_ser(*m2++);lxhex(ssz?(uint64_t)ssz:0ull);g_lx_ser(\']\');}'
if old_nls not in t:
    print("FAIL nls stash"); i=t.find("R312b-NLS"); print(repr(t[i:i+150]) if i>=0 else None); sys.exit(1)
t=t.replace(old_nls,new_nls,1)
print("OK nls stash")
# Add GetNlsSectionPtr 0x4d before 0x50 handler or after 0x49
old_50='nr==0x50ull){ void** pbase=(void**)(uintptr_t)g_lx_a3;'
new_50=('nr==0x4dull){ uint32_t sec=(uint32_t)g_lx_a3; void** pbase=(void**)(uintptr_t)g_lx_a2; uint32_t* psz=(uint32_t*)(uintptr_t)g_lx_a4;'
' if(g_lx_nls_base&&pbase&&(uint64_t)(uintptr_t)pbase>=0x1000ull){ *pbase=(void*)(uintptr_t)g_lx_nls_base; if(psz&&(uint64_t)(uintptr_t)psz>=0x1000ull) *psz=(uint32_t)(g_lx_nls_sz?g_lx_nls_sz:0x1000ull); g_lx_result=0;'
' if(g_lx_ser){const char* m="[R314-NLSPTR sec=";while(*m)g_lx_ser(*m++);lxhex((uint64_t)sec);const char* m2=" b=";while(*m2)g_lx_ser(*m2++);lxhex(g_lx_nls_base);g_lx_ser(\']\');} }'
' else g_lx_result=0xC0000034ull; } else if(nr==0x50ull){ void** pbase=(void**)(uintptr_t)g_lx_a3;')
if old_50 not in t:
    print("FAIL 0x50"); sys.exit(1)
t=t.replace(old_50,new_50,1)
print("OK 0x4d")
# Log PEB heap after NLS
old_nls2='g_lx_nls_base=(uint64_t)(uintptr_t)page; g_lx_nls_sz=ssz?(uint64_t)ssz:want; g_lx_result=0; if(g_lx_ser){const char* m="[R312b-NLS base=";'
new_nls2=('g_lx_nls_base=(uint64_t)(uintptr_t)page; g_lx_nls_sz=ssz?(uint64_t)ssz:want; g_lx_result=0;'
' { uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0xC0000101u)); uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;'
' if(teb>=0x10000ull&&g_lx_ser){ uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull); uint64_t heap=0,ldr=0; if(peb>=0x10000ull){ heap=*(uint64_t*)(uintptr_t)(peb+0x30ull); ldr=*(uint64_t*)(uintptr_t)(peb+0x18ull); }'
' const char* m="[R314-PEB heap=";while(*m)g_lx_ser(*m++);lxhex(heap);const char* m2=" ldr=";while(*m2)g_lx_ser(*m2++);lxhex(ldr);g_lx_ser(\']\'); } }'
' if(g_lx_ser){const char* m="[R312b-NLS base=";'
)
if old_nls2 not in t:
    print("FAIL nls2"); sys.exit(1)
t=t.replace(old_nls2,new_nls2,1)
print("OK peb log")
if t==orig:
    print("FAIL no change"); sys.exit(1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r314",p,"delta",len(t)-len(orig))
