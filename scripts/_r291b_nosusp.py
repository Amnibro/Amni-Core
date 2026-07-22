#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
old='if(g_lx_ser){ const char* m="[R290-INITPARK sus="; while(*m)g_lx_ser(*m++); g_lx_ser((char)(\'0\'+(rb[8]&1))); g_lx_ser(\']\'); } if(g_lx_clone_cur&&g_lx_cur_idx>=0)lx_park();'
new='rb[8]=0; if(g_lx_ser){ const char* m="[R291-NOSUSP]"; while(*m)g_lx_ser(*m++); } if(g_lx_clone_cur&&g_lx_cur_idx>=0){ for(int _pk=0;_pk<80;_pk++){ if(!lx_run_one())break; } }'
assert old in d, "INITPARK block not found"
d=d.replace(old,new,1)
old2='else if(a0==0x1001ull){ g_lx_gsbase=a1; g_lx_setgs=1; { extern int g_wine_test; if(g_wine_test&&g_lx_ser){ const char* m="[R291-SET-GS teb="; while(*m)g_lx_ser(*m++); lxhex(a1); g_lx_ser(\']\'); } } return 0; }'
new2='else if(a0==0x1001ull){ g_lx_gsbase=a1; g_lx_setgs=1; { extern int g_wine_test; if(g_wine_test&&g_lx_ser){ const char* m="[R291-SET-GS teb="; while(*m)g_lx_ser(*m++); lxhex(a1); if(a1>=0x1000ull){ uint64_t self=*(uint64_t*)(uintptr_t)(a1+0x30ull); uint64_t peb=*(uint64_t*)(uintptr_t)(a1+0x60ull); const char* m2=" self="; while(*m2)g_lx_ser(*m2++); lxhex(self); const char* m3=" peb="; while(*m3)g_lx_ser(*m3++); lxhex(peb); if(peb>=0x1000ull){ uint64_t ph=*(uint64_t*)(uintptr_t)(peb+0x30ull); const char* m4=" heap="; while(*m4)g_lx_ser(*m4++); lxhex(ph);} } g_lx_ser(\']\'); } } return 0; }'
assert old2 in d, "SET-GS block not found"
d=d.replace(old2,new2,1)
bal=0
for c in d:
    bal+=1 if c=='{' else (-1 if c=='}' else 0)
assert bal==0, bal
p.write_text(d,encoding="utf-8")
print("r291b ok", "R291-NOSUSP" in d, "INITPARK" in d, "self=" in d)
