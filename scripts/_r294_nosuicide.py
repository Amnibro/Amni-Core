#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
assert "R294-NOSUICIDE" not in d
# add handle counter near pe_tr
if "g_lx_pe_hnext" not in d:
    d=d.replace("uint64_t g_lx_pe_tr[16];","uint64_t g_lx_pe_tr[16]; static uint64_t g_lx_pe_hnext=0x180ull;",1)
# replace registry NOT_FOUND with fake handles for open/create key; keep query value NOT_FOUND
old_reg="} else if(nr==0x66ull||nr==0x22ull||nr==0x63ull||nr==0x9bull||nr==0x9dull){ g_lx_result=0xC0000034ull; }"
new_reg=(
"} else if(nr==0x66ull||nr==0x22ull){"
" uint64_t* ph=(uint64_t*)(uintptr_t)g_lx_a3;"
" if(ph&&(uint64_t)(uintptr_t)ph>=0x1000ull){ *ph=g_lx_pe_hnext++; if(g_lx_pe_hnext<0x180ull)g_lx_pe_hnext=0x180ull; g_lx_result=0;"
" if(g_wine_test&&g_lx_ser){ const char* m=\"[R294-KEY h=\"; while(*m)g_lx_ser(*m++); lxhex(*ph); g_lx_ser(']'); } }"
" else g_lx_result=0xC0000005ull;"
" } else if(nr==0x63ull){ g_lx_result=0xC0000034ull;"
" } else if(nr==0x9bull||nr==0x9dull){ g_lx_result=0xC0000034ull; }"
)
assert old_reg in d, "reg block missing"
d=d.replace(old_reg,new_reg,1)
# token query success with zeros
old_tok="} else if(nr==0x87ull){ g_lx_result=0xC0000003ull; }"
new_tok=(
"} else if(nr==0x87ull){"
" uint8_t* buf=(uint8_t*)(uintptr_t)g_lx_a4; uint32_t len=(uint32_t)g_lx_a5;"
" if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=4u){ uint32_t n=len>128u?128u:len; for(uint32_t zi=0;zi<n;zi++)buf[zi]=0; g_lx_result=0; }"
" else g_lx_result=0;"
" if(g_wine_test&&g_lx_ser){ const char* m=\"[R294-TOKEN]\"; while(*m)g_lx_ser(*m++); }"
" }"
)
assert old_tok in d, "token block missing"
d=d.replace(old_tok,new_tok,1)
# terminate: swallow self-kill
old_term="} else if(nr==0xd8ull){ g_lx_exited=1; g_lx_code=(int)g_lx_a2; g_lx_result=0; if(g_lx_ser){ const char* m=\"[R293-TERM]\"; while(*m)g_lx_ser(*m++); } }"
new_term=(
"} else if(nr==0xd8ull){"
" uint64_t th=g_lx_a3; int code=(int)g_lx_a2;"
" if(th==0ull||th==0xffffffffffffffffull||th==0xffffffffull||(g_lx_gsbase&&th==(g_lx_gsbase&0xffffffffffffull))){"
" g_lx_result=0; if(g_lx_ser){ const char* m=\"[R294-NOSUICIDE code=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)(uint32_t)code); g_lx_ser(']'); }"
" } else {"
" g_lx_exited=1; g_lx_code=code; g_lx_result=0; if(g_lx_ser){ const char* m=\"[R294-TERM h=\"; while(*m)g_lx_ser(*m++); lxhex(th); const char* m2=\" code=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)(uint32_t)code); g_lx_ser(']'); }"
" }"
" }"
)
assert old_term in d, "term block missing"
d=d.replace(old_term,new_term,1)
# raise: don't clear gsbase immediately on first few - only stop after many; actually keep stop but log code from exception record if possible
# leave RAISE-STOP as is
# bump pe log tag
d=d.replace('"[R293-PE nr="','"[R294-PE nr="',1)
bal=0
for c in d:
    bal+=1 if c=='{' else (-1 if c=='}' else 0)
assert bal==0, bal
p.write_text(d,encoding="utf-8")
print("r294 ok", "R294-NOSUICIDE" in d, "R294-KEY" in d, "R294-TOKEN" in d)
