#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
old="if(rr>0||(uint64_t)rr>0x1000ull){ if(pbase)*pbase=(void*)(uintptr_t)rr; if(psize&&want)*psize=want; g_lx_result=0; } else g_lx_result=0xC0000017ull;"
new="if(rr>=0x1000ll){ if(pbase)*pbase=(void*)(uintptr_t)rr; if(psize&&want)*psize=want; g_lx_result=0; } else g_lx_result=0xC0000017ull;"
assert old in d, "success check not found"
d=d.replace(old,new,1)
old2='if(g_wine_test&&g_lx_ser){ const char* m="[R293-NTAVM r="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)rr); const char* m2=" st="; while(*m2)g_lx_ser(*m2++); lxhex(g_lx_result); g_lx_ser(\']\'); }'
new2='if(g_wine_test&&g_lx_ser){ const char* m="[R293-NTAVM r="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)rr); const char* m2=" want="; while(*m2)g_lx_ser(*m2++); lxhex(want); const char* m3=" st="; while(*m3)g_lx_ser(*m3++); lxhex(g_lx_result); g_lx_ser(\']\'); }'
if old2 in d: d=d.replace(old2,new2,1)
else: print("log skip")
p.write_text(d,encoding="utf-8")
print("r293b ok", "rr>=0x1000ll" in d)
