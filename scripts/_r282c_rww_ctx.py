#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
# extend RWW log with idx and self_pid and cr3
old='if(a1&&a2>=4){ unsigned rq=*(const unsigned*)(const void*)(uintptr_t)a1; const char* m3=" req="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)rq); } g_lx_ser(\']\'); }'
if old not in s:
 i=s.find("req=")
 print(repr(s[i-100:i+150]) if i>=0 else "none")
 raise SystemExit(1)
new=(
'if(a1&&a2>=4){ unsigned rq=*(const unsigned*)(const void*)(uintptr_t)a1; const char* m3=" req="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)rq); } '
'const char* m4=" idx="; while(*m4)g_lx_ser(*m4++); lxhex((uint64_t)(int64_t)g_lx_cur_idx); '
'const char* m5=" spid="; while(*m5)g_lx_ser(*m5++); lxhex((uint64_t)(int64_t)g_lx_self_pid); '
'{ uint64_t _c; __asm__ volatile("mov %%cr3,%0":"=r"(_c)); const char* m6=" cr3="; while(*m6)g_lx_ser(*m6++); lxhex(_c&0x000FFFFFFFFFF000ull); } '
'g_lx_ser(\']\'); }'
)
s=s.replace(old,new,1)
# Prefer self_pid rebind ONLY (drop CR3 fallback that steals parent)
old2=(
"if(g_lx_cur_idx<0||g_lx_cur_idx>=LX_NTH||!g_lx_pend[g_lx_cur_idx].used){"
" int sp=g_lx_self_pid; for(int zi=0;zi<LX_NTH;zi++){ if(g_lx_pend[zi].used&&g_lx_pend[zi].forkstyle&&(int)g_lx_pend[zi].tid==sp){ g_lx_cur_idx=zi; break; } }"
" if(g_lx_cur_idx<0){ uint64_t _c; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(_c)); _c&=0x000FFFFFFFFFF000ull;"
" for(int zi=0;zi<LX_NTH;zi++){ if(g_lx_pend[zi].used&&g_lx_pend[zi].forkstyle&&(g_lx_pend[zi].fk_cr3&0x000FFFFFFFFFF000ull)==_c){ g_lx_cur_idx=zi; break; } } }"
" }"
)
if old2 not in s:
 # find the block
 i=s.find("int sp=g_lx_self_pid")
 print(repr(s[i-80:i+400]) if i>=0 else "no sp block")
else:
 new2=(
"if(g_lx_cur_idx<0||g_lx_cur_idx>=LX_NTH||!g_lx_pend[g_lx_cur_idx].used||!g_lx_pend[g_lx_cur_idx].forkstyle){"
" int sp=g_lx_self_pid; int hit=-1; for(int zi=0;zi<LX_NTH;zi++){ if(g_lx_pend[zi].used&&g_lx_pend[zi].forkstyle&&(int)g_lx_pend[zi].tid==sp){ hit=zi; break; } }"
" if(hit>=0)g_lx_cur_idx=hit;"
" }"
 )
 s=s.replace(old2,new2,1)
 print("rebind: self_pid only, no CR3 steal")
lp.write_text(s,encoding="utf-8")
print("r282c: RWW ctx log + safer rebind")
