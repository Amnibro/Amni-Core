#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
old="kill_sibling_threads(void){    if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used){ g_lx_self_pid=(int)g_lx_pend[g_lx_cur_idx].tid; if(g_lx_self_pid<=1)g_lx_self_pid=2; }    for(int ri=0;ri<LX_NTH;ri++){ if(!g_lx_pend[ri].forkstyle) g_lx_pend[ri].used=0; }    g_lx_clone_cur=0; g_lx_cur_idx=-1;}"
if old not in s:
 old2="kill_sibling_threads(void){"
 i=s.find(old2)
 print(repr(s[i:i+350]) if i>=0 else "missing")
 raise SystemExit(1)
new=(
"kill_sibling_threads(void){"
" int keep_idx=-1; amni_jmpbuf_t* keep_cc=0;"
" if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used){"
" g_lx_self_pid=(int)g_lx_pend[g_lx_cur_idx].tid; if(g_lx_self_pid<=1)g_lx_self_pid=2;"
" if(g_lx_pend[g_lx_cur_idx].forkstyle){ keep_idx=g_lx_cur_idx; keep_cc=g_lx_clone_cur; }"
" }"
" for(int ri=0;ri<LX_NTH;ri++){ if(!g_lx_pend[ri].forkstyle) g_lx_pend[ri].used=0; }"
" if(keep_idx>=0){ g_lx_cur_idx=keep_idx; g_lx_clone_cur=keep_cc; }"
" else { g_lx_clone_cur=0; g_lx_cur_idx=-1; }"
"}"
)
s=s.replace(old,new,1)
# also: on wine read when cur_idx<0, rebind to forkstyle pend matching CR3
old3="case 0: { int64_t rr=0; { if(a2==0x40ull){ extern void reply_stash_clear(void); reply_stash_clear(); }"
if old3 not in s: raise SystemExit("case0 head missing")
new3=(
"case 0: { int64_t rr=0; "
"{ if(g_lx_cur_idx<0){ uint64_t _c; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(_c)); _c&=0x000FFFFFFFFFF000ull; "
"for(int zi=0;zi<LX_NTH;zi++){ if(g_lx_pend[zi].used&&g_lx_pend[zi].forkstyle&&(g_lx_pend[zi].fk_cr3&0x000FFFFFFFFFF000ull)==_c){ g_lx_cur_idx=zi; break; } } } }"
"{ if(a2==0x40ull){ extern void reply_stash_clear(void); reply_stash_clear(); }"
)
s=s.replace(old3,new3,1)
lp.write_text(s,encoding="utf-8")
print("r277b: keep forkstyle idx on kill_sibling + rebind cur_idx by CR3 on read")
