#!/usr/bin/env python3
import pathlib,sys
root=pathlib.Path(__file__).resolve().parents[1]
lx=root/"src"/"kernel"/"linuxabi.c"
t=lx.read_text(encoding="utf-8",errors="replace")
old='else if(nr==0xe0ull){ lx_pem_del(g_lx_a2); g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m="[R298-UNMAP base="; while(*m)g_lx_ser(*m++); lxhex(g_lx_a2); g_lx_ser(\']\'); } }'
new=('else if(nr==0xe0ull){ uint64_t ub=g_lx_a2; if(g_lx_nls_base&&ub&&(ub==g_lx_nls_base||(ub>=g_lx_nls_base&&ub<g_lx_nls_base+g_lx_nls_sz))){ g_lx_result=0; if(g_lx_ser){const char* m="[R317d-NLS-KEEP]";while(*m)g_lx_ser(*m++);} } else { lx_pem_del(ub); if(g_lx_api&&g_lx_api->sys_munmap&&ub>=0x10000ull) g_lx_api->sys_munmap((void*)(uintptr_t)ub,0x1000ull); g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m="[R298-UNMAP base="; while(*m)g_lx_ser(*m++); lxhex(ub); g_lx_ser(\']\'); } } }')
if old not in t:
    print("FAIL unmap"); i=t.find("nr==0xe0ull"); print(repr(t[i:i+200]) if i>=0 else None); sys.exit(1)
t=t.replace(old,new,1)
lx.write_text(t,encoding="utf-8",newline="\n")
print("OK r317d NLS-KEEP")
