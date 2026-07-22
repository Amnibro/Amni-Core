#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
old=(
"case 0: { int64_t rr=0; { extern int64_t reply_stash_take(int,void*,uint64_t); "
"int64_t st=reply_stash_take((int)a0,(void*)(uintptr_t)a1,a2); if(st>0){ rr=st; "
"{ extern int g_wine_test; static int stl=0; if(g_wine_test&&stl++<40&&g_lx_ser){ "
"const char* m=\"[RPL-TAKE fd=\"; while(*m)g_lx_ser(*m++); lxhex(a0); "
"const char* m2=\" n=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)st); g_lx_ser(']'); } } "
"goto lx_read_done; } }"
)
if old not in s:
 i=s.find("case 0: { int64_t rr=0")
 print(repr(s[i:i+350]) if i>=0 else "no case0")
 raise SystemExit("case0 head not found")
new=(
"case 0: { int64_t rr=0; { if(a2==0x40ull){ extern void reply_stash_clear(void); reply_stash_clear(); } "
"else { extern int64_t reply_stash_take(int,void*,uint64_t); "
"int64_t st=reply_stash_take((int)a0,(void*)(uintptr_t)a1,a2); if(st>0){ rr=st; "
"{ extern int g_wine_test; static int stl=0; if(g_wine_test&&stl++<40&&g_lx_ser){ "
"const char* m=\"[RPL-TAKE fd=\"; while(*m)g_lx_ser(*m++); lxhex(a0); "
"const char* m2=\" n=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)st); g_lx_ser(']'); } } "
"goto lx_read_done; } } }"
)
s=s.replace(old,new,1)
old2=(
"if(got==(int64_t)rs){ void* rd=*(void**)(void*)((char*)(uintptr_t)a1+72); "
"if(rd){ unsigned char* d=(unsigned char*)rd; for(unsigned zi=0;zi<rs;zi++)d[zi]=tmp[zi]; "
"{ extern void reply_stash_clear(void); reply_stash_clear(); } "
"const char* mf=\"[RPL-FILL rd=\"; while(*mf)g_lx_ser(*mf++); lxhex((uint64_t)(uintptr_t)rd); "
"uint64_t _c3; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(_c3)); "
"const char* mc=\" cr3=\"; while(*mc)g_lx_ser(*mc++); lxhex(_c3&0x000FFFFFFFFFF000ull); "
"const char* mi=\" idx=\"; while(*mi)g_lx_ser(*mi++); lxhex((uint64_t)(int64_t)g_lx_cur_idx); g_lx_ser(']'); "
"const char* mc2=\"[RPL-NO-STASH]\"; while(*mc2)g_lx_ser(*mc2++); } "
"else { extern void reply_stash_put(int,const uint8_t*,unsigned); reply_stash_put((int)a0,tmp,(unsigned)rs); "
"const char* ms=\"[RPL-STASH n=\"; while(*ms)g_lx_ser(*ms++); lxhex((uint64_t)rs); g_lx_ser(']'); } }"
)
if old2 not in s:
 i=s.find("RPL-NO-STASH")
 print("nostash region",repr(s[i-200:i+200]) if i>=0 else "none")
 raise SystemExit("fill block not found")
new2=(
"if(got==(int64_t)rs){ extern void reply_stash_put(int,const uint8_t*,unsigned); "
"reply_stash_put((int)a0,tmp,(unsigned)rs); void* rd=*(void**)(void*)((char*)(uintptr_t)a1+72); "
"if(rd){ unsigned char* d=(unsigned char*)rd; for(unsigned zi=0;zi<rs;zi++)d[zi]=tmp[zi]; "
"const char* mf=\"[RPL-FILL rd=\"; while(*mf)g_lx_ser(*mf++); lxhex((uint64_t)(uintptr_t)rd); "
"uint64_t _c3; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(_c3)); "
"const char* mc=\" cr3=\"; while(*mc)g_lx_ser(*mc++); lxhex(_c3&0x000FFFFFFFFFF000ull); "
"const char* mi=\" idx=\"; while(*mi)g_lx_ser(*mi++); lxhex((uint64_t)(int64_t)g_lx_cur_idx); g_lx_ser(']'); } "
"const char* ms=\"[RPL-STASH n=\"; while(*ms)g_lx_ser(*ms++); lxhex((uint64_t)rs); g_lx_ser(']'); }"
)
s=s.replace(old2,new2,1)
lp.write_text(s,encoding="utf-8")
print("r277: header-clear stash + restore FILL stash")
