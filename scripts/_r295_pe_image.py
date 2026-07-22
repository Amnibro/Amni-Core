#!/usr/bin/env python3
from pathlib import Path
# --- linuxabi: PE file/section/mapview + path helper ---
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
assert "R295-MAP" not in d
# globals after pe_low
gmark="static uint64_t g_lx_pe_hnext=0x180ull; static uint64_t g_lx_pe_low=0x4000000ull;"
if gmark not in d:
    gmark="static uint64_t g_lx_pe_hnext=0x180ull;"
    if gmark not in d:
        raise SystemExit("pe globals missing")
    d=d.replace(gmark, gmark+" static uint64_t g_lx_pe_low=0x4000000ull;",1)
gmark="static uint64_t g_lx_pe_hnext=0x180ull; static uint64_t g_lx_pe_low=0x4000000ull;"
d=d.replace(gmark, gmark+
" enum { LX_PEF=12, LX_PES=12 };"
" static struct { int used; uint8_t* data; uint32_t size; } g_lx_pef[LX_PEF];"
" static struct { int used; int fi; uint64_t maxsz; int img; } g_lx_pes[LX_PES];"
" static int lx_pe_load_path(const char* path,uint8_t** od,uint32_t* osz){"
" extern uint8_t* amni_mfs_get(const char*,uint32_t*); uint32_t sz=0; uint8_t* p=amni_mfs_get(path,&sz);"
" if(p&&sz){ *od=p; *osz=sz; return 0; } return -1; }"
" static int lx_pe_map_image(const uint8_t* file,uint32_t fsz,uint8_t* base,uint64_t blen){"
" if(!file||fsz<0x40||!base||file[0]!='M'||file[1]!='Z')return -1;"
" uint32_t el=*(const uint32_t*)(const void*)(file+0x3c); if(el+0x18>=fsz)return -1;"
" const uint8_t* nt=file+el; if(nt[0]!='P'||nt[1]!='E')return -1;"
" uint16_t nsec=*(const uint16_t*)(const void*)(nt+6); uint16_t optsz=*(const uint16_t*)(const void*)(nt+20);"
" uint32_t soh=*(const uint32_t*)(const void*)(nt+24+60); uint32_t soi=*(const uint32_t*)(const void*)(nt+24+56);"
" if(soi>blen||soh>fsz)return -1; for(uint32_t i=0;i<soi&&i<blen;i++)base[i]=0;"
" uint32_t hc=soh<fsz?soh:fsz; for(uint32_t i=0;i<hc;i++)base[i]=file[i];"
" const uint8_t* sec=nt+24+optsz;"
" for(uint16_t s=0;s<nsec;s++){ const uint8_t* sh=sec+s*40;"
" uint32_t va=*(const uint32_t*)(const void*)(sh+12); uint32_t vs=*(const uint32_t*)(const void*)(sh+8);"
" uint32_t rs=*(const uint32_t*)(const void*)(sh+16); uint32_t pr=*(const uint32_t*)(const void*)(sh+20);"
" uint32_t n=rs; if(vs&&vs<n)n=vs; if(pr+n>fsz) continue; if((uint64_t)va+n>blen) continue;"
" for(uint32_t i=0;i<n;i++)base[va+i]=file[pr+i]; }"
" return (int)soi; }"
,1)
# Replace OpenFile NOT_FOUND and add CreateSection/MapView before QueryValue
old="} else if(nr==0x63ull){ g_lx_result=0xC0000034ull; } else if(nr==0x9bull||nr==0x9dull){ g_lx_result=0xC0000034ull; }"
new=(
"} else if(nr==0x63ull||nr==0x1full){"
" uint64_t* ph=(uint64_t*)(uintptr_t)g_lx_a3; uint8_t* oa=(uint8_t*)(uintptr_t)g_lx_a4;"
" const char* pick=0;"
" if(oa&&(uint64_t)(uintptr_t)oa>=0x1000ull){ uint64_t us=*(uint64_t*)(void*)(oa+16); if(us>=0x1000ull){ uint16_t ul=*(uint16_t*)(uintptr_t)us; uint64_t ub=*(uint64_t*)(uintptr_t)(us+8);"
" if(ub>=0x1000ull&&ul>0&&ul<512){ static char pn[260]; int n=0; const uint16_t* w=(const uint16_t*)(uintptr_t)ub; for(int i=0;i<ul/2&&n<250;i++){ uint16_t c=w[i]; if(c<128)pn[n++]=(char)c; } pn[n]=0;"
" for(int i=0;pn[i];i++) if(pn[i]>='A'&&pn[i]<='Z') pn[i]=(char)(pn[i]+32);"
" if(n>0){ if(strstr_has(pn,\"kernel32\")) pick=\"/usr/lib/wine/x86_64-windows/kernel32.dll\";"
" else if(strstr_has(pn,\"ntdll\")&&strstr_has(pn,\"windows\")) pick=\"/usr/lib/wine/x86_64-windows/ntdll.dll\";"
" else if(strstr_has(pn,\"wineboot\")) pick=\"/usr/lib/wine/x86_64-windows/wineboot.exe\";"
" else if(strstr_has(pn,\"kernelbase\")) pick=\"/usr/lib/wine/x86_64-windows/kernelbase.dll\";"
" else if(strstr_has(pn,\"ucrtbase\")) pick=\"/usr/lib/wine/x86_64-windows/ucrtbase.dll\";"
" else if(strstr_has(pn,\"sechost\")) pick=\"/usr/lib/wine/x86_64-windows/sechost.dll\";"
" else if(strstr_has(pn,\"advapi\")) pick=\"/usr/lib/wine/x86_64-windows/advapi32.dll\";"
" else if(strstr_has(pn,\"user32\")) pick=\"/usr/lib/wine/x86_64-windows/user32.dll\";"
" else if(strstr_has(pn,\"gdi32\")) pick=\"/usr/lib/wine/x86_64-windows/gdi32.dll\";"
" else if(strstr_has(pn,\"apisetschema\")) pick=\"/usr/lib/wine/x86_64-windows/apisetschema.dll\";"
" } } } }"
" int fi=-1; if(pick){ uint8_t* pd=0; uint32_t psz=0; if(lx_pe_load_path(pick,&pd,&psz)==0){ for(int i=0;i<LX_PEF;i++) if(!g_lx_pef[i].used){ g_lx_pef[i].used=1; g_lx_pef[i].data=pd; g_lx_pef[i].size=psz; fi=i; break; } } }"
" if(fi>=0&&ph&&(uint64_t)(uintptr_t)ph>=0x1000ull){ *ph=0x200ull+(uint64_t)fi; g_lx_result=0; if(g_lx_ser){ const char* m=\"[R295-OPEN fi=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)fi); g_lx_ser(']'); } }"
" else g_lx_result=0xC0000034ull;"
" } else if(nr==0x2bull){"
" uint64_t* ph=(uint64_t*)(uintptr_t)g_lx_a3; uint64_t fh=g_lx_a5; int fi=(int)(fh-0x200ull);"
" int img=1; int si=-1; if(fi>=0&&fi<LX_PEF&&g_lx_pef[fi].used){ for(int i=0;i<LX_PES;i++) if(!g_lx_pes[i].used){ g_lx_pes[i].used=1; g_lx_pes[i].fi=fi; g_lx_pes[i].maxsz=g_lx_pef[fi].size; g_lx_pes[i].img=img; si=i; break; } }"
" if(si>=0&&ph&&(uint64_t)(uintptr_t)ph>=0x1000ull){ *ph=0x300ull+(uint64_t)si; g_lx_result=0; if(g_lx_ser){ const char* m=\"[R295-SECT si=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)si); g_lx_ser(']'); } } else g_lx_result=0xC0000008ull;"
" } else if(nr==0x5cull){"
" uint64_t sh=g_lx_a3; int si=(int)(sh-0x300ull); void** pbase=(void**)(uintptr_t)g_lx_a4; uint64_t* psize=(uint64_t*)(uintptr_t)g_lx_a5;"
" if(si>=0&&si<LX_PES&&g_lx_pes[si].used){ int fi=g_lx_pes[si].fi; uint8_t* file=g_lx_pef[fi].data; uint32_t fsz=g_lx_pef[fi].size;"
" uint64_t want=0x100000ull; if(file&&fsz>=0x40){ uint32_t el=*(uint32_t*)(void*)(file+0x3c); if(el+24+60<fsz) want=*(uint32_t*)(void*)(file+el+24+56); if(want<0x1000ull)want=0x10000ull; if(want>0x2000000ull)want=0x2000000ull; }"
" uint64_t tryva=(g_lx_pe_low+0xffffull)&~0xffffull; int64_t rr=-1;"
" if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap((void*)(uintptr_t)tryva,want,7,0x32); rr=(int64_t)(intptr_t)r; if(rr<0x10000ll){ r=g_lx_api->sys_mmap(0,want,7,0x22); rr=(int64_t)(intptr_t)r; } }"
" if(rr>=0x10000ll){ int img=lx_pe_map_image(file,fsz,(uint8_t*)(uintptr_t)rr,want); if(img>0){ if(pbase)*pbase=(void*)(uintptr_t)rr; if(psize)*psize=(uint64_t)img; g_lx_pe_low=(uint64_t)rr+want; g_lx_result=0;"
" if(g_lx_ser){ const char* m=\"[R295-MAP r=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)rr); const char* m2=\" img=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)img); g_lx_ser(']'); } }"
" else g_lx_result=0xC000007bull; } else g_lx_result=0xC0000017ull;"
" } else g_lx_result=0xC0000008ull;"
" } else if(nr==0x78ull){ g_lx_result=0;"
" } else if(nr==0x9bull||nr==0x9dull){ g_lx_result=0xC0000034ull; }"
)
# need strstr_has helper - use simple inline
# Replace strstr_has with manual loops to avoid needing libc strstr
new=new.replace("strstr_has(pn,\"kernel32\")","lx_has(pn,\"kernel32\")")
for s in ["ntdll","windows","wineboot","kernelbase","ucrtbase","sechost","advapi","user32","gdi32","apisetschema"]:
    new=new.replace(f'strstr_has(pn,\"{s}\")', f'lx_has(pn,\"{s}\")')
# add lx_has near lx_pe_load_path
if "static int lx_has(" not in d:
    d=d.replace("static int lx_pe_load_path",
        "static int lx_has(const char* h,const char* n){ if(!h||!n)return 0; for(int i=0;h[i];i++){ int j=0; for(;n[j]&&h[i+j];j++) if(h[i+j]!=n[j]) break; if(!n[j]) return 1; } return 0; }"
        " static int lx_pe_load_path",1)
if old not in d:
    print("open block missing")
    i=d.find("nr==0x63ull")
    print(repr(d[i:i+120]))
    raise SystemExit(1)
d=d.replace(old,new,1)
# CreateSection: fh might be in different arg - NtCreateSection first is SectionHandle, FileHandle is later
# NtCreateSection(
#  PHANDLE SectionHandle, // r10=a3
#  ACCESS_MASK DesiredAccess, // rdx=a2
#  POBJECT_ATTRIBUTES, // r8=a4
#  PLARGE_INTEGER MaximumSize, // r9=a5
#  ULONG SectionPageProtection, // stack+28
#  ULONG AllocationAttributes, // stack+30
#  HANDLE FileHandle // stack+38
# )
# Fix CreateSection to read FileHandle from stack
old_sect="} else if(nr==0x2bull){ uint64_t* ph=(uint64_t*)(uintptr_t)g_lx_a3; uint64_t fh=g_lx_a5; int fi=(int)(fh-0x200ull);"
# replace the create section block we just inserted - fix fh from stack
import re
# Fix: read FileHandle from guest_rsp+0x38
d=d.replace(
"uint64_t* ph=(uint64_t*)(uintptr_t)g_lx_a3; uint64_t fh=g_lx_a5; int fi=(int)(fh-0x200ull);",
"uint64_t* ph=(uint64_t*)(uintptr_t)g_lx_a3; uint64_t fh=g_lx_guest_rsp?*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x38ull):0; int fi=(int)(fh-0x200ull);",
1)
# MapView: SectionHandle is first arg r10=a3, BaseAddress is 3rd r8=a4, ViewSize is more complex
# NtMapViewOfSection(
#  HANDLE SectionHandle, // r10 = a3
#  HANDLE ProcessHandle, // rdx = a2
#  PVOID *BaseAddress, // r8 = a4
#  ULONG_PTR ZeroBits, // r9 = a5
#  SIZE_T CommitSize, // stack+28
#  PLARGE_INTEGER SectionOffset, // stack+30
#  PSIZE_T ViewSize, // stack+38
#  ...
# )
# Fix psize to come from stack ViewSize pointer
d=d.replace(
"} else if(nr==0x5cull){ uint64_t sh=g_lx_a3; int si=(int)(sh-0x300ull); void** pbase=(void**)(uintptr_t)g_lx_a4; uint64_t* psize=(uint64_t*)(uintptr_t)g_lx_a5;",
"} else if(nr==0x5cull){ uint64_t sh=g_lx_a3; int si=(int)(sh-0x300ull); void** pbase=(void**)(uintptr_t)g_lx_a4; uint64_t* psize=g_lx_guest_rsp?(uint64_t*)(uintptr_t)*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x38ull):0; if(!psize||(uint64_t)(uintptr_t)psize<0x1000ull) psize=0;",
1)
bal=0
for c in d:
    bal+=1 if c=='{' else (-1 if c=='}' else 0)
assert bal==0, bal
p.write_text(d,encoding="utf-8")
print("linuxabi r295 ok", "R295-MAP" in d, "R295-OPEN" in d, "lx_pe_map_image" in d)
# --- efi_main: preload key PE dlls ---
ep=Path("src/kernel/efi_main.c")
ed=ep.read_text(encoding="utf-8",errors="replace")
if "kernel32.dll" not in ed[ed.find("amni_lx_cache_real"):ed.find("amni_lx_cache_real")+800]:
    # extend pre array
    old_pre='static const char* pre[]={"/lib/ld-musl-x86_64.so.1","/usr/lib/wine/x86_64-unix/ntdll.so"'
    if old_pre in ed:
        ed=ed.replace(old_pre,
            'static const char* pre[]={"/lib/ld-musl-x86_64.so.1","/usr/lib/wine/x86_64-unix/ntdll.so"'
            ',"/usr/lib/wine/x86_64-windows/ntdll.dll","/usr/lib/wine/x86_64-windows/kernel32.dll"'
            ',"/usr/lib/wine/x86_64-windows/kernelbase.dll","/usr/lib/wine/x86_64-windows/ucrtbase.dll"'
            ',"/usr/lib/wine/x86_64-windows/sechost.dll","/usr/lib/wine/x86_64-windows/advapi32.dll"'
            ',"/usr/lib/wine/x86_64-windows/apisetschema.dll"',1)
        print("pre[] extended")
    # also stage under dosdevices after wineboot stage
    marker='amni_mfs_preload("/wineprefix/drive_c/windows/system32/wineboot.exe",wbd,wbsz);'
    if marker in ed and "R295-STAGE" not in ed:
        extra=marker+(
            '{static const char* pe[]={"/usr/lib/wine/x86_64-windows/kernel32.dll","/usr/lib/wine/x86_64-windows/kernelbase.dll","/usr/lib/wine/x86_64-windows/ntdll.dll","/usr/lib/wine/x86_64-windows/ucrtbase.dll","/usr/lib/wine/x86_64-windows/apisetschema.dll",0};'
            'for(int pi=0;pe[pi];pi++){uint32_t psz=0;uint8_t* pd=amni_mfs_get(pe[pi],&psz);if(pd&&psz){const char* bn=pe[pi];while(*bn)bn++;while(bn>pe[pi]&&bn[-1]!=\'/\')bn--;'
            'char dp[180];int di=0;const char* px="/wineprefix/drive_c/windows/system32/";for(int k=0;px[k]&&di<160;k++)dp[di++]=px[k];for(int k=0;bn[k]&&di<178;k++)dp[di++]=bn[k];dp[di]=0;'
            'amni_mfs_preload(dp,pd,psz);ser_puts("[R295-STAGE ");ser_puts(dp);ser_puts("]\\n");}}}'
        )
        ed=ed.replace(marker,extra,1)
        print("dosdevices stage added")
    ep.write_text(ed,encoding="utf-8")
else:
    print("efi_main already has kernel32 preload path")
# --- efi_syscalls: low free mmap for wine ---
sp=Path("src/kernel/efi_syscalls.c")
sd=sp.read_text(encoding="utf-8",errors="replace")
if "R295-LOFREE" not in sd:
    # inject after pages computed, for !addr free placement prefer low
    needle="uint64_t pages = (len + 4095) / 4096;"
    if needle in sd:
        inj=(
            needle
            " { extern int g_wine_test; if(g_wine_test&&!addr&&len>0&&len<=0x4000000ull){"
            " static uint64_t s_lo=0x10000000ull; uint64_t va=(s_lo+0xffffull)&~0xffffull;"
            " if(va+((len+4095)&~4095ull)<0x70000000ull){"
            " uint64_t pg=(len+4095)/4096; extern uint64_t g_ws_pool_cur,g_ws_pool_end;"
            " uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pg*0x1000ull;"
            " if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end&&amni_map_phys(va,pp,pg)==0){"
            " g_ws_pool_cur=pp+ln; memset((void*)(uintptr_t)va,0,(size_t)ln); s_lo=va+ln;"
            " if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m=\"[R295-LOFREE va=\";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);"
            " for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}"
            " return (void*)(uintptr_t)va; }}}}"
        )
        sd=sd.replace(needle,inj,1)
        sp.write_text(sd,encoding="utf-8")
        print("LOFREE injected")
    else:
        print("mmap needle missing")
else:
    print("LOFREE already")
print("r295 patch done")
