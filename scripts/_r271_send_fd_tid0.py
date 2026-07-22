#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
s=p.read_text(encoding="utf-8",errors="replace")
old=("case 46: { if(!a1||!g_lx_api||!g_lx_api->sys_sendto)return -38; uint8_t* m=(uint8_t*)(uintptr_t)a1; "
"uint64_t iovp=*(uint64_t*)(void*)(m+16),iovn=*(uint64_t*)(void*)(m+24); if(!iovp||!iovn)return -14; "
"uint8_t* iov=(uint8_t*)(uintptr_t)iovp; uint64_t name=*(uint64_t*)(void*)(m+0); int64_t tot=0; int full=1; "
"uint64_t want=0; for(uint64_t i=0;i<iovn;i++)want+=*(uint64_t*)(void*)(iov+16*i+8); for(uint64_t i=0;i<iovn;i++){")
new=("case 46: { if(!a1||!g_lx_api||!g_lx_api->sys_sendto)return -38; uint8_t* m=(uint8_t*)(uintptr_t)a1; "
"uint64_t iovp=*(uint64_t*)(void*)(m+16),iovn=*(uint64_t*)(void*)(m+24); if(!iovp||!iovn)return -14; "
"uint8_t* iov=(uint8_t*)(uintptr_t)iovp; uint64_t name=*(uint64_t*)(void*)(m+0); int64_t tot=0; int full=1; "
"uint64_t want=0; for(uint64_t i=0;i<iovn;i++)want+=*(uint64_t*)(void*)(iov+16*i+8); "
"{ uint64_t cmsg0=*(uint64_t*)(void*)(m+32),cmsglen0=*(uint64_t*)(void*)(m+40); "
"if(cmsg0&&cmsglen0>=20&&want==8&&iovn==1){ uint8_t* c0=(uint8_t*)(uintptr_t)cmsg0; "
"uint64_t cl0=*(uint64_t*)(void*)(c0+0); int lv0=*(int*)(void*)(c0+8),ty0=*(int*)(void*)(c0+12); "
"if(lv0==1&&ty0==1&&cl0>=20){ uint8_t* b0=(uint8_t*)(uintptr_t)*(uint64_t*)(void*)(iov+0); "
"uint32_t oldtid=*(uint32_t*)(void*)b0; if(oldtid){ *(uint32_t*)(void*)b0=0; "
"{ extern int g_wine_test; static int zt=0; if(g_wine_test&&zt++<40&&g_lx_ser){ "
"const char* ms=\"[SEND-FD-TID0 was=\"; while(*ms)g_lx_ser(*ms++); lxhex((uint64_t)oldtid); g_lx_ser(']'); } } } } } } "
"for(uint64_t i=0;i<iovn;i++){")
if old not in s:
 raise SystemExit("case46 pattern missing")
s=s.replace(old,new,1)
p.write_text(s,encoding="utf-8",newline="\n")
print("brace", s.count("{")-s.count("}"))
print("SEND-FD-TID0", "SEND-FD-TID0" in s)
