#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
# After successful write for wine, if len==0x40 and fd unix-ish, log req type and pump server
old=(
"extern int g_wine_test; static int rw=0; if(g_wine_test&&a0>=16&&rw++<80&&g_lx_ser){ const char* m=\"[RWW fd=\"; while(*m)g_lx_ser(*m++); lxhex(a0); const char* l2=\" len=\"; while(*l2)g_lx_ser(*l2++); lxhex(a2); const char* r2=\" r=\"; while(*r2)g_lx_ser(*r2++); lxhex((uint64_t)wr); g_lx_ser(']'); }"
)
if old not in s:
 i=s.find("[RWW fd=")
 print(repr(s[i-80:i+200]) if i>=0 else "none")
 raise SystemExit(1)
new=(
"extern int g_wine_test; static int rw=0; if(g_wine_test&&wr>0&&a2>=8&&rw++<120&&g_lx_ser){ const char* m=\"[RWW fd=\"; while(*m)g_lx_ser(*m++); lxhex(a0); const char* l2=\" len=\"; while(*l2)g_lx_ser(*l2++); lxhex(a2); const char* r2=\" r=\"; while(*r2)g_lx_ser(*r2++); lxhex((uint64_t)wr); if(a1&&a2>=4){ unsigned rq=*(const unsigned*)(const void*)(uintptr_t)a1; const char* m3=\" req=\"; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)rq); } g_lx_ser(']'); } "
"if(g_wine_test&&wr==(int64_t)a2&&a2==0x40ull){ for(int pz=0;pz<LX_NTH;pz++){ if(!lx_run_one())break; } }"
)
s=s.replace(old,new,1)
# Also log RWW for fd>=3 not just >=16
old2="g_wine_test&&a0>=16&&rw++<80"
# already replaced in new. Good.
# After open_mapping-style, ensure write path for low fds too - change threshold was a0>=16, now all in new via wr>0&&a2>=8 without a0>=16
lp.write_text(s,encoding="utf-8")
print("r282: RWW logs req type + pump after 64-byte write")
