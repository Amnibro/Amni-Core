#!/usr/bin/env python3
import pathlib,sys
root=pathlib.Path(__file__).resolve().parents[1]
lx=root/"src"/"kernel"/"linuxabi.c"
t=lx.read_text(encoding="utf-8",errors="replace")
old=('if(want==0xaa000ull){ uint64_t cands[2]={0x6ffffff40000ull,0x7ffffe000000ull}; for(int ci=0;ci<2&&!aliased;ci++){ uint64_t c=cands[ci]; uint8_t* cp=(uint8_t*)(uintptr_t)c; if(cp[0]!=\'M\'||cp[1]!=\'Z\') continue; uint32_t elc=*(uint32_t*)(void*)(cp+0x3c); if(elc+0x58u>0x10000u) continue; if(cp[elc]!=\'P\'||cp[elc+1]!=\'E\') continue; uint32_t soic=*(uint32_t*)(void*)(cp+elc+24+56); if(soic!=0xaa000u) continue; rr=(int64_t)c; aliased=1; if(g_lx_ser){const char* m="[R313-NTDLL-ALIAS r=";while(*m)g_lx_ser(*m++);lxhex(c);g_lx_ser(\']\');} } } if(!aliased){')
new=('if(want==0xaa000ull){ int got_pref=0; if(pref>=0x170000000ull&&pref<0x180000000ull&&g_lx_api&&g_lx_api->sys_mmap){ if(g_lx_api->sys_munmap) g_lx_api->sys_munmap((void*)(uintptr_t)pref,want); void* rp=g_lx_api->sys_mmap((void*)(uintptr_t)pref,want,7,0x32); if((uint64_t)(uintptr_t)rp==pref){ rr=(int64_t)pref; got_pref=1; if(g_lx_ser){const char* m="[R317b-NTDLL-PREF r=";while(*m)g_lx_ser(*m++);lxhex(pref);g_lx_ser(\']\');} } } if(!got_pref){ uint64_t cands[2]={0x6ffffff40000ull,0x7ffffe000000ull}; for(int ci=0;ci<2&&!aliased;ci++){ uint64_t c=cands[ci]; uint8_t* cp=(uint8_t*)(uintptr_t)c; if(cp[0]!=\'M\'||cp[1]!=\'Z\') continue; uint32_t elc=*(uint32_t*)(void*)(cp+0x3c); if(elc+0x58u>0x10000u) continue; if(cp[elc]!=\'P\'||cp[elc+1]!=\'E\') continue; uint32_t soic=*(uint32_t*)(void*)(cp+elc+24+56); if(soic!=0xaa000u) continue; rr=(int64_t)c; aliased=1; if(g_lx_ser){const char* m="[R313-NTDLL-ALIAS r=";while(*m)g_lx_ser(*m++);lxhex(c);g_lx_ser(\']\');} { uint8_t* bp=(uint8_t*)(uintptr_t)c; for(uint64_t zi=0x98000ull;zi<0x9b510ull;zi++) bp[zi]=0; if(g_lx_ser){const char* m2="[R317b-BSS0]";while(*m2)g_lx_ser(*m2++);} } } } } if(!aliased&&rr<0x10000ll){')
if old not in t:
    print("FAIL"); i=t.find("want==0xaa000ull"); print(repr(t[i:i+180]) if i>=0 else None); sys.exit(1)
t=t.replace(old,new,1)
lx.write_text(t,encoding="utf-8",newline="\n")
print("OK r317b pref-first + bss0 on alias")
