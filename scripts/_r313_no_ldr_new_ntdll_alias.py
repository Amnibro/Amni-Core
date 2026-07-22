#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
orig=t
old_ens=('if(!ldr||ldr<0x10000ull||ldr>0x00007fffffffffull){'
' for(int i=0;i<12;i++) g_lx_fake_ldr[i]=0; *(uint32_t*)(void*)g_lx_fake_ldr=0x58u; *((uint8_t*)(void*)g_lx_fake_ldr+4)=0;'
' for(int list=0;list<3;list++){ uint64_t head=(uint64_t)(uintptr_t)g_lx_fake_ldr+0x10ull+(uint64_t)list*0x10ull; uint64_t* h=(uint64_t*)(uintptr_t)head; h[0]=h[1]=head; }'
' *(uint64_t*)(uintptr_t)(peb+0x18ull)=(uint64_t)(uintptr_t)g_lx_fake_ldr;'
' if(g_lx_ser){const char* m="[R309-PEB-LDR-NEW]";while(*m)g_lx_ser(*m++);} return; }')
new_ens=('if(!ldr||ldr<0x10000ull||ldr>0x00007fffffffffull){'
' int pem_n=0; for(int pi=0;pi<LX_PEM;pi++) if(g_lx_pem[pi].used) pem_n++;'
' if(pem_n>0){ if(g_lx_ser){const char* m="[R313-SKIP-NEW]";while(*m)g_lx_ser(*m++);} return; }'
' for(int i=0;i<12;i++) g_lx_fake_ldr[i]=0; *(uint32_t*)(void*)g_lx_fake_ldr=0x58u; *((uint8_t*)(void*)g_lx_fake_ldr+4)=0;'
' for(int list=0;list<3;list++){ uint64_t head=(uint64_t)(uintptr_t)g_lx_fake_ldr+0x10ull+(uint64_t)list*0x10ull; uint64_t* h=(uint64_t*)(uintptr_t)head; h[0]=h[1]=head; }'
' *(uint64_t*)(uintptr_t)(peb+0x18ull)=(uint64_t)(uintptr_t)g_lx_fake_ldr;'
' if(g_lx_ser){const char* m="[R313-PEB-LDR-NEW]";while(*m)g_lx_ser(*m++);} return; }')
if old_ens not in t:
    print("FAIL ensure_ldr"); i=t.find("R309-PEB-LDR-NEW"); print(repr(t[i-80:i+120]) if i>=0 else "none"); sys.exit(1)
t=t.replace(old_ens,new_ens,1)
# ntdll alias: before try mmap in MAP path, if size is ntdll SOI, reuse unix-mapped image
old_map=('uint64_t tryva=(pref>=0x10000ull)?(pref&~0xffffull):((g_lx_pe_low<0x7ffffe000000ull)?0x7ffffe000000ull:((g_lx_pe_low+0xffffull)&~0xffffull)); int64_t rr=-1;'
' if(g_lx_api&&g_lx_api->sys_munmap) g_lx_api->sys_munmap((void*)(uintptr_t)tryva,want);')
new_map=('uint64_t tryva=(pref>=0x10000ull)?(pref&~0xffffull):((g_lx_pe_low<0x7ffffe000000ull)?0x7ffffe000000ull:((g_lx_pe_low+0xffffull)&~0xffffull)); int64_t rr=-1;'
' if(want==0xaa000ull){ uint64_t cands[3]={0x6ffffff40000ull,0x7ffffe000000ull,pref&~0xffffull};'
' for(int ci=0;ci<3;ci++){ uint64_t c=cands[ci]; if(c<0x10000ull) continue; uint8_t* cp=(uint8_t*)(uintptr_t)c;'
' if(cp[0]==\'M\'&&cp[1]==\'Z\'){ uint32_t elc=*(uint32_t*)(void*)(cp+0x3c); if(elc+0x58u<0xaa000u&&cp[elc]==\'P\'&&cp[elc+1]==\'E\'){'
' uint32_t soic=*(uint32_t*)(void*)(cp+elc+24+56); if(soic==0xaa000u||soic==want){ rr=(int64_t)c;'
' if(pbase)*pbase=(void*)(uintptr_t)c; if(psize)*psize=(uint64_t)soic; lx_pem_add(c,(uint64_t)soic); g_lx_result=0;'
' if(g_lx_ser){const char* m="[R313-NTDLL-ALIAS r=";while(*m)g_lx_ser(*m++);lxhex(c);g_lx_ser(\']\');}'
' goto lx_map_done; } } } } }'
' if(g_lx_api&&g_lx_api->sys_munmap) g_lx_api->sys_munmap((void*)(uintptr_t)tryva,want);')
if old_map not in t:
    print("FAIL map anchor"); i=t.find("uint64_t tryva=(pref"); print("idx",i); sys.exit(1)
t=t.replace(old_map,new_map,1)
# add label before closing of successful map path - find R309-NOCLR end of success block
# Actually goto lx_map_done needs a label. Place label after MAP success block ends, before failure else.
# Find: after NOCLR / success, the structure is:
# if(img>0&&MZ){ ... NOCLR } else g_lx_result=c000007b
# Insert label just before the final closing of the nr==0x5c handler success path.
# Simpler: don't use goto - use a flag instead.
t=t.replace(new_map, new_map.replace('goto lx_map_done; } } } } }',
' /*alias*/ if(0){} else { int _alias=1; (void)_alias;'
' /* fall through with rr set - skip mmap by wrapping */ } } } } }').replace(
'if(g_lx_api&&g_lx_api->sys_munmap) g_lx_api->sys_munmap((void*)(uintptr_t)tryva,want);',
'if(rr<0x10000ll){ if(g_lx_api&&g_lx_api->sys_munmap) g_lx_api->sys_munmap((void*)(uintptr_t)tryva,want);'),1)
# That got messy. Re-read and do clean rewrite.
print("partial - rewriting cleanly")
t=orig
t=t.replace(old_ens,new_ens,1)
# Clean ntdll alias without goto:
old_map2=('uint64_t tryva=(pref>=0x10000ull)?(pref&~0xffffull):((g_lx_pe_low<0x7ffffe000000ull)?0x7ffffe000000ull:((g_lx_pe_low+0xffffull)&~0xffffull)); int64_t rr=-1;'
' if(g_lx_api&&g_lx_api->sys_munmap) g_lx_api->sys_munmap((void*)(uintptr_t)tryva,want);'
' if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap((void*)(uintptr_t)tryva,want,7,0x32); rr=(int64_t)(intptr_t)r;')
new_map2=('uint64_t tryva=(pref>=0x10000ull)?(pref&~0xffffull):((g_lx_pe_low<0x7ffffe000000ull)?0x7ffffe000000ull:((g_lx_pe_low+0xffffull)&~0xffffull)); int64_t rr=-1; int aliased=0;'
' if(want==0xaa000ull){ uint64_t cands[2]={0x6ffffff40000ull,0x7ffffe000000ull};'
' for(int ci=0;ci<2&&!aliased;ci++){ uint64_t c=cands[ci]; uint8_t* cp=(uint8_t*)(uintptr_t)c;'
' if(cp[0]==\'M\'&&cp[1]==\'Z\'){ uint32_t elc=*(uint32_t*)(void*)(cp+0x3c);'
' if(elc+0x58u<0x1000u) continue; if(cp[elc]!=\'P\'||cp[elc+1]!=\'E\') continue;'
' uint32_t soic=*(uint32_t*)(void*)(cp+elc+24+56); if(soic!=0xaa000u) continue;'
' rr=(int64_t)c; aliased=1; if(g_lx_ser){const char* m="[R313-NTDLL-ALIAS r=";while(*m)g_lx_ser(*m++);lxhex(c);g_lx_ser(\']\');} } } }'
' if(!aliased){ if(g_lx_api&&g_lx_api->sys_munmap) g_lx_api->sys_munmap((void*)(uintptr_t)tryva,want);'
' if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap((void*)(uintptr_t)tryva,want,7,0x32); rr=(int64_t)(intptr_t)r;')
if old_map2 not in t:
    print("FAIL map2"); sys.exit(1)
t=t.replace(old_map2,new_map2,1)
# Close the if(!aliased){ after the mmap fallback chain ends - find the MAP-EMPTY and success handling
# Current after mmap tries:
# if(rr<0x10000ll&&pref){ low retry }
# if(rr<0x10000ll){ nonfixed }
# }  // end sys_mmap
# if(rr>=0x10000ll){ int img=...
# For aliased, we skip mmap but need img path to accept existing PE without re-map_image.
# After mmap block, if aliased: treat as map_image success without rewrite
old_img=('if(rr>=0x10000ll){ int img=lx_pe_map_image(file,fsz,(uint8_t*)(uintptr_t)rr,want);')
new_img=('if(!aliased){ /* close non-alias mmap attempts */ } if(rr>=0x10000ll){ int img=aliased?(int)want:lx_pe_map_image(file,fsz,(uint8_t*)(uintptr_t)rr,want);'
' if(aliased){ /* keep existing PE bytes */ } else ')
# Wait that breaks the if(img>0 structure. Better:
new_img=('if(rr>=0x10000ll){ int img=aliased?(int)0xaa000:lx_pe_map_image(file,fsz,(uint8_t*)(uintptr_t)rr,want);')
if old_img not in t:
    print("FAIL img"); sys.exit(1)
t=t.replace(old_img,new_img,1)
# Close brace for if(!aliased) after mmap section - need matching braces
# Count: we opened if(!aliased){ if(munmap) if(mmap){ ... need close before if(rr>=
# Looking at structure after our replace - the mmap block ends with } } for if mmap and retries
# Find: if(rr<0x10000ll){ r=sys_mmap(0... 
# After all mmap attempts there should be closing braces for if(sys_mmap)
# Insert closing } for !aliased before if(rr>=
old_close=('if(rr>=0x10000ll){ int img=aliased?(int)0xaa000:lx_pe_map_image')
# Need to close !aliased before this. The original had:
# if(sys_mmap){ try... } if(rr>=
# We have: if(!aliased){ if(munmap) if(sys_mmap){ try... 
# missing } for !aliased
# Search for pattern ending mmap attempts
idx=t.find(old_close)
if idx<0:
    print("FAIL close search"); sys.exit(1)
# look backward for "if(rr<0x10000ll){ r=g_lx_api->sys_mmap(0"
back=t.rfind('if(rr<0x10000ll){ r=g_lx_api->sys_mmap(0,want,7,0x22); rr=(int64_t)(intptr_t)r; } }',0,idx)
if back<0:
    # try without spaces
    print("searching mmap end...")
    back=t.rfind('sys_mmap(0,want,7,0x22)',0,idx)
    print("back",back, "ctx", repr(t[back:back+120]) if back>=0 else None)
    # find closing after this
    end=t.find('}', back)
    # the structure is: if(rr<0){r=mmap0} }  }  for if mmap
    chunk=t[back:idx]
    print("chunk between mmap0 and img:", repr(chunk[:200]))
# Simpler approach: use aliased to skip munmap/mmap by wrapping condition differently
# Re-do from orig with cleaner structure
print("RESTART clean")
t=orig
t=t.replace(old_ens,new_ens,1)
# Inject alias check right after want/pref computed, before tryva mmap - fully self-contained success path
anchor=('if(si>=0&&si<LX_PES&&g_lx_pes[si].used){ int fi=g_lx_pes[si].fi; uint8_t* file=g_lx_pef[fi].data; uint32_t fsz=g_lx_pef[fi].size; uint64_t want=0x100000ull;')
# find unique longer string including pref computation end
old_block=('uint64_t tryva=(pref>=0x10000ull)?(pref&~0xffffull):((g_lx_pe_low<0x7ffffe000000ull)?0x7ffffe000000ull:((g_lx_pe_low+0xffffull)&~0xffffull)); int64_t rr=-1; if(g_lx_api&&g_lx_api->sys_munmap) g_lx_api->sys_munmap((void*)(uintptr_t)tryva,want); if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap((void*)(uintptr_t)tryva,want,7,0x32); rr=(int64_t)(intptr_t)r; if(rr<0x10000ll&&pref){ r=g_lx_api->sys_mmap((void*)(uintptr_t)((g_lx_pe_low+0xffffull)&~0xffffull),want,7,0x32); rr=(int64_t)(intptr_t)r; } if(rr<0x10000ll){ r=g_lx_api->sys_mmap(0,want,7,0x22); rr=(int64_t)(intptr_t)r; } } if(rr>=0x10000ll){ int img=lx_pe_map_image(file,fsz,(uint8_t*)(uintptr_t)rr,want);')
new_block=('uint64_t tryva=(pref>=0x10000ull)?(pref&~0xffffull):((g_lx_pe_low<0x7ffffe000000ull)?0x7ffffe000000ull:((g_lx_pe_low+0xffffull)&~0xffffull)); int64_t rr=-1; int img=-1; int aliased=0;'
' if(want==0xaa000ull){ uint64_t cands[2]={0x6ffffff40000ull,0x7ffffe000000ull}; for(int ci=0;ci<2&&!aliased;ci++){ uint64_t c=cands[ci]; uint8_t* cp=(uint8_t*)(uintptr_t)c; if(cp[0]!=\'M\'||cp[1]!=\'Z\') continue; uint32_t elc=*(uint32_t*)(void*)(cp+0x3c); if(elc+0x58u>0x10000u) continue; if(cp[elc]!=\'P\'||cp[elc+1]!=\'E\') continue; uint32_t soic=*(uint32_t*)(void*)(cp+elc+24+56); if(soic!=0xaa000u) continue; rr=(int64_t)c; img=(int)soic; aliased=1; if(g_lx_ser){const char* m="[R313-NTDLL-ALIAS r=";while(*m)g_lx_ser(*m++);lxhex(c);g_lx_ser(\']\');} } }'
' if(!aliased){ if(g_lx_api&&g_lx_api->sys_munmap) g_lx_api->sys_munmap((void*)(uintptr_t)tryva,want); if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap((void*)(uintptr_t)tryva,want,7,0x32); rr=(int64_t)(intptr_t)r; if(rr<0x10000ll&&pref){ r=g_lx_api->sys_mmap((void*)(uintptr_t)((g_lx_pe_low+0xffffull)&~0xffffull),want,7,0x32); rr=(int64_t)(intptr_t)r; } if(rr<0x10000ll){ r=g_lx_api->sys_mmap(0,want,7,0x22); rr=(int64_t)(intptr_t)r; } } if(rr>=0x10000ll) img=lx_pe_map_image(file,fsz,(uint8_t*)(uintptr_t)rr,want); }'
' if(rr>=0x10000ll){ if(!aliased){ /* img already set */ } else { /* img set */ } if(0){ int img=lx_pe_map_image(file,fsz,(uint8_t*)(uintptr_t)rr,want);')
# This still messy with double img. Let me be cleaner.
new_block=('uint64_t tryva=(pref>=0x10000ull)?(pref&~0xffffull):((g_lx_pe_low<0x7ffffe000000ull)?0x7ffffe000000ull:((g_lx_pe_low+0xffffull)&~0xffffull)); int64_t rr=-1; int img=-1; int aliased=0;'
' if(want==0xaa000ull){ uint64_t cands[2]={0x6ffffff40000ull,0x7ffffe000000ull}; for(int ci=0;ci<2&&!aliased;ci++){ uint64_t c=cands[ci]; uint8_t* cp=(uint8_t*)(uintptr_t)c; if(cp[0]!=\'M\'||cp[1]!=\'Z\') continue; uint32_t elc=*(uint32_t*)(void*)(cp+0x3c); if(elc+0x58u>0x10000u) continue; if(cp[elc]!=\'P\'||cp[elc+1]!=\'E\') continue; uint32_t soic=*(uint32_t*)(void*)(cp+elc+24+56); if(soic!=0xaa000u) continue; rr=(int64_t)c; img=(int)soic; aliased=1; if(g_lx_ser){const char* m="[R313-NTDLL-ALIAS r=";while(*m)g_lx_ser(*m++);lxhex(c);g_lx_ser(\']\');} } }'
' if(!aliased){ if(g_lx_api&&g_lx_api->sys_munmap) g_lx_api->sys_munmap((void*)(uintptr_t)tryva,want); if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap((void*)(uintptr_t)tryva,want,7,0x32); rr=(int64_t)(intptr_t)r; if(rr<0x10000ll&&pref){ r=g_lx_api->sys_mmap((void*)(uintptr_t)((g_lx_pe_low+0xffffull)&~0xffffull),want,7,0x32); rr=(int64_t)(intptr_t)r; } if(rr<0x10000ll){ r=g_lx_api->sys_mmap(0,want,7,0x22); rr=(int64_t)(intptr_t)r; } } if(rr>=0x10000ll) img=lx_pe_map_image(file,fsz,(uint8_t*)(uintptr_t)rr,want); }'
' if(rr>=0x10000ll&&img>0){ ')
# Original was: if(rr>=0x10000ll){ int img=lx_pe_map_image(...); if(img>0&&!MZ){ MAP-EMPTY...
# We need to replace through map_image call and keep MAP-EMPTY logic for !aliased
# MAP-EMPTY block: if(img>0&&!MZ){ remap }
# For aliased, img>0 and MZ present so MAP-EMPTY skips. Good.
# But original declares int img inside if(rr). Our img is outside.
# Replace carefully from tryva through map_image call only.
if old_block not in t:
    print("FAIL old_block"); sys.exit(1)
# Use version that preserves MAP-EMPTY flow:
new_block=('uint64_t tryva=(pref>=0x10000ull)?(pref&~0xffffull):((g_lx_pe_low<0x7ffffe000000ull)?0x7ffffe000000ull:((g_lx_pe_low+0xffffull)&~0xffffull)); int64_t rr=-1; int aliased=0;'
' if(want==0xaa000ull){ uint64_t cands[2]={0x6ffffff40000ull,0x7ffffe000000ull}; for(int ci=0;ci<2&&!aliased;ci++){ uint64_t c=cands[ci]; uint8_t* cp=(uint8_t*)(uintptr_t)c; if(cp[0]!=\'M\'||cp[1]!=\'Z\') continue; uint32_t elc=*(uint32_t*)(void*)(cp+0x3c); if(elc+0x58u>0x10000u) continue; if(cp[elc]!=\'P\'||cp[elc+1]!=\'E\') continue; uint32_t soic=*(uint32_t*)(void*)(cp+elc+24+56); if(soic!=0xaa000u) continue; rr=(int64_t)c; aliased=1; if(g_lx_ser){const char* m="[R313-NTDLL-ALIAS r=";while(*m)g_lx_ser(*m++);lxhex(c);g_lx_ser(\']\');} } }'
' if(!aliased){ if(g_lx_api&&g_lx_api->sys_munmap) g_lx_api->sys_munmap((void*)(uintptr_t)tryva,want); if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap((void*)(uintptr_t)tryva,want,7,0x32); rr=(int64_t)(intptr_t)r; if(rr<0x10000ll&&pref){ r=g_lx_api->sys_mmap((void*)(uintptr_t)((g_lx_pe_low+0xffffull)&~0xffffull),want,7,0x32); rr=(int64_t)(intptr_t)r; } if(rr<0x10000ll){ r=g_lx_api->sys_mmap(0,want,7,0x22); rr=(int64_t)(intptr_t)r; } } }'
' if(rr>=0x10000ll){ int img=aliased?(int)0xaa000:lx_pe_map_image(file,fsz,(uint8_t*)(uintptr_t)rr,want);')
t=t.replace(old_block,new_block,1)
# MAP-EMPTY should not run for aliased (MZ present). Good.
# Also skip ensure_ldr on MAP when pem already has entries - change MAP call to only fix_ldr after first
old_mapcall='lx_peb_ensure_ldr(); lx_peb_fix_ldr();'
# only first occurrence in MAP path - there may be multiple. replace_all carefully - ensure is also called from PE entry
# Count
print("ensure+fix count", t.count(old_mapcall))
# Only in MAP path - unique context with MAP-SELF after
old_ms='lx_peb_ensure_ldr(); lx_peb_fix_ldr(); { uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0xC0000101u)); uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst; if(teb>=0x10000ull){ uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull); if(peb>=0x10000ull&&peb<=0x00007fffffffffull){ uint64_t ldr=*(uint64_t*)(uintptr_t)(peb+0x18ull); if(ldr>=0x10000ull&&ldr<=0x00007fffffffffull){ for(int list=0;list<3;list++){ uint64_t head=ldr+0x10ull+(uint64_t)list*0x10ull; uint64_t* h=(uint64_t*)(uintptr_t)head; uint64_t fl=h[0]; if(!fl||fl<0x10000ull||fl>0x00007fffffffffull){ h[0]=h[1]=head; } } if(g_lx_ser){const char* m="[R307-MAP-SELF]";while(*m)g_lx_ser(*m++);} } } } }'
new_ms='lx_peb_fix_ldr(); { uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0xC0000101u)); uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst; if(teb>=0x10000ull){ uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull); if(peb>=0x10000ull&&peb<=0x00007fffffffffull){ uint64_t ldr=*(uint64_t*)(uintptr_t)(peb+0x18ull); if(ldr>=0x10000ull&&ldr<=0x00007fffffffffull){ for(int list=0;list<3;list++){ uint64_t head=ldr+0x10ull+(uint64_t)list*0x10ull; uint64_t* h=(uint64_t*)(uintptr_t)head; uint64_t fl=h[0]; if(!fl||fl<0x10000ull||fl>0x00007fffffffffull){ h[0]=h[1]=head; } } if(g_lx_ser){const char* m="[R313-MAP-SELF]";while(*m)g_lx_ser(*m++);} } } } }'
if old_ms not in t:
    print("WARN MAP-SELF block missing, ensure_ldr pem guard still applied")
else:
    t=t.replace(old_ms,new_ms,1)
    print("OK MAP path no ensure_ldr")
if t==orig:
    print("FAIL no change"); sys.exit(1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r313",p,"delta",len(t)-len(orig))
