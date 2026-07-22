from pathlib import Path
p=Path(__file__).resolve().parents[1]/"src/kernel/linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
# Locate FILL block start
s=t.find("if(g_wine_test&&rr==0x40&&a0>=3")
if s<0:
    print("gate start missing")
    raise SystemExit(1)
e=t.find("lx_read_done:", s)
if e<0:
    print("lx_read_done missing")
    raise SystemExit(1)
# Replace entire block from if(g_wine_test&&rr... through just before lx_read_done
# Always FILL when rs>0 and data available; log capped; guard rd pointer; keep a0 in [3,16)
new=(
"if(g_wine_test&&rr==0x40&&a0>=3&&a0<16&&a1){"
" const uint8_t* b=(const uint8_t*)(uintptr_t)a1;"
" unsigned rs=*(const unsigned*)(const void*)(b+4);"
" if(rs&&rs<0x1000u){"
" extern int64_t amni_efi_pipe_avail(int);"
" int64_t avl=amni_efi_pipe_avail((int)a0);"
" static int avlg=0;"
" if(avlg++<200&&g_lx_ser){"
" const char* m=\"[RPL-AVAIL fd=\"; while(*m)g_lx_ser(*m++); lxhex(a0);"
" const char* m2=\" rs=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)rs);"
" const char* m3=\" av=\"; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)avl); g_lx_ser(']');"
" }"
" if(avl>=(int64_t)rs&&rs>0&&rs<=2048){"
" uint8_t tmp[2048];"
" int64_t got=(g_lx_api&&g_lx_api->sys_read)?(int64_t)g_lx_api->sys_read((int)a0,tmp,rs):0;"
" if(got==(int64_t)rs){"
" extern void reply_stash_put(int,const uint8_t*,unsigned);"
" reply_stash_put((int)a0,tmp,(unsigned)rs);"
" void* rd=*(void**)(void*)((char*)(uintptr_t)a1+72);"
" uint64_t rdv=(uint64_t)(uintptr_t)rd;"
" if(rdv>0x10000ull&&rdv<0x0000800000000000ull){"
" unsigned char* d=(unsigned char*)rd;"
" for(unsigned zi=0;zi<rs;zi++)d[zi]=tmp[zi];"
" if(g_lx_ser){"
" const char* mf=\"[RPL-FILL rd=\"; while(*mf)g_lx_ser(*mf++); lxhex(rdv);"
" uint64_t _c3; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(_c3));"
" const char* mc=\" cr3=\"; while(*mc)g_lx_ser(*mc++); lxhex(_c3&0x000FFFFFFFFFF000ull);"
" const char* mi=\" idx=\"; while(*mi)g_lx_ser(*mi++); lxhex((uint64_t)(int64_t)g_lx_cur_idx);"
" g_lx_ser(']');"
" }"
" }"
" if(g_lx_ser){ const char* ms=\"[RPL-STASH n=\"; while(*ms)g_lx_ser(*ms++); lxhex((uint64_t)rs); g_lx_ser(']'); }"
" }"
" }"
" }"
" } "
)
old=t[s:e]
t=t[:s]+new+t[e:]
p.write_text(t,encoding="utf-8")
print("rewrote FILL block", len(old), "->", len(new))
# verify
t2=p.read_text(encoding="utf-8")
assert "av++<40" not in t2
assert "RPL-FILL rd=" in t2
assert "rdv>0x10000ull" in t2
print("ok")
