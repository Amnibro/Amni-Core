#!/usr/bin/env python3
from pathlib import Path
es=Path("src/kernel/efi_syscalls.c")
s=es.read_text(encoding="utf-8",errors="replace")
old="static void reply_stash_clear(void){ g_reply_stash.fd=-1; g_reply_stash.n=0; }"
new="void reply_stash_clear(void){ g_reply_stash.fd=-1; g_reply_stash.n=0; }"
if old not in s: raise SystemExit("clear not found")
es.write_text(s.replace(old,new,1),encoding="utf-8")
print("efi_syscalls: reply_stash_clear exported")
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
old=(
"if(got==(int64_t)rs){ extern void reply_stash_put(int,const uint8_t*,unsigned); "
"reply_stash_put((int)a0,tmp,(unsigned)rs); void* rd=*(void**)(void*)((char*)(uintptr_t)a1+72); "
"if(rd){ unsigned char* d=(unsigned char*)rd; for(unsigned zi=0;zi<rs;zi++)d[zi]=tmp[zi]; "
"const char* mf=\"[RPL-FILL rd=\"; while(*mf)g_lx_ser(*mf++); lxhex((uint64_t)(uintptr_t)rd); "
"uint64_t _c3; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(_c3)); "
"const char* mc=\" cr3=\"; while(*mc)g_lx_ser(*mc++); lxhex(_c3&0x000FFFFFFFFFF000ull); "
"const char* mi=\" idx=\"; while(*mi)g_lx_ser(*mi++); lxhex((uint64_t)(int64_t)g_lx_cur_idx); g_lx_ser(']'); } "
"const char* ms=\"[RPL-STASH n=\"; while(*ms)g_lx_ser(*ms++); lxhex((uint64_t)rs); g_lx_ser(']'); }"
)
if old not in s:
 i=s.find("reply_stash_put")
 print("snippet:",repr(s[i:i+600]) if i>=0 else "none")
 raise SystemExit("fill block not found")
new=(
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
lp.write_text(s.replace(old,new,1),encoding="utf-8")
print("linuxabi: FILL clears stash when rd set")
