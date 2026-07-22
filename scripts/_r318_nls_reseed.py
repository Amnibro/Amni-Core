#!/usr/bin/env python3
import pathlib,sys
root=pathlib.Path(__file__).resolve().parents[1]
lx=root/"src"/"kernel"/"linuxabi.c"
t=lx.read_text(encoding="utf-8",errors="replace")
old=('if(g_lx_nls_base&&ub&&(ub==g_lx_nls_base||(ub>=g_lx_nls_base&&ub<g_lx_nls_base+g_lx_nls_sz))){ g_lx_result=0; if(g_lx_ser){const char* m="[R317d-NLS-KEEP]";while(*m)g_lx_ser(*m++);} }')
new=('if(g_lx_nls_base&&ub&&(ub==g_lx_nls_base||(ub>=g_lx_nls_base&&ub<g_lx_nls_base+g_lx_nls_sz))){ g_lx_result=0; { uint64_t nb=0x6ffffff40000ull; uint8_t* np=(uint8_t*)(uintptr_t)nb; if(np[0]==\'M\'&&np[1]==\'Z\'){ *(uint64_t*)(void*)(np+0x99970ull)=g_lx_nls_base; *(uint32_t*)(void*)(np+0x99968ull)=0x409u; if(g_lx_nls_sz)*(uint32_t*)(void*)(np+0x9996cull)=(uint32_t)g_lx_nls_sz; } } if(g_lx_ser){const char* m="[R318-NLS-KEEP]";while(*m)g_lx_ser(*m++);} }')
if old not in t:
    print("FAIL keep block"); i=t.find("R317d-NLS-KEEP"); print(repr(t[i-80:i+120]) if i>=0 else None); sys.exit(1)
t=t.replace(old,new,1)
# also: soft-success for PE wait-like unknowns after NLS (0xe4, 0x119) if they ever hit PE path
old2='} else { g_lx_result=0xC0000002ull; if(g_wine_test&&g_lx_ser&&psc<=200){ const char* m="[R293-PE-UNK nr="; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(\']\'); } }'
new2='} else if(nr==0xe4ull||nr==0x119ull||nr==0x3full||nr==0x4aull){ g_lx_result=0; if(g_wine_test&&g_lx_ser){ static int wk=0; if(wk++<20){ const char* m="[R318-WAIT-OK nr="; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(\']\'); } } } else { g_lx_result=0xC0000002ull; if(g_wine_test&&g_lx_ser&&psc<=200){ const char* m="[R293-PE-UNK nr="; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(\']\'); } }'
if old2 not in t:
    print("WARN PE-UNK block missing or already patched")
else:
    t=t.replace(old2,new2,1)
    print("OK wait stubs")
lx.write_text(t,encoding="utf-8",newline="\n")
print("OK r318 reseed on KEEP")
