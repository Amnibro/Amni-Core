#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old=('nr==0x50ull){ void** pbase=(void**)(uintptr_t)g_lx_a3; uint32_t* plcid=(uint32_t*)(uintptr_t)g_lx_a2; uint64_t* psz=(uint64_t*)(uintptr_t)g_lx_a4;'
' void* page=0; if(g_lx_api&&g_lx_api->sys_mmap) page=g_lx_api->sys_mmap(0,0x10000ull,3,0x22);'
' if(page&&(uint64_t)(uintptr_t)page>=0x1000ull){ uint8_t* d=(uint8_t*)page; for(uint32_t i=0;i<0x1000u;i++) d[i]=0;'
' if(pbase&&(uint64_t)(uintptr_t)pbase>=0x1000ull) *pbase=page;'
' if(plcid&&(uint64_t)(uintptr_t)plcid>=0x1000ull) *plcid=0x409u;'
' if(psz&&(uint64_t)(uintptr_t)psz>=0x1000ull) *psz=0x1000ull;'
' g_lx_result=0; if(g_lx_ser){const char* m="[R312-NLS base=";while(*m)g_lx_ser(*m++);lxhex((uint64_t)(uintptr_t)page);g_lx_ser(\']\');} }'
' else g_lx_result=0xC0000017ull; }')
new=('nr==0x50ull){ void** pbase=(void**)(uintptr_t)g_lx_a3; uint32_t* plcid=(uint32_t*)(uintptr_t)g_lx_a2; uint64_t* psz=(uint64_t*)(uintptr_t)g_lx_a4;'
' uint8_t* src=0; uint32_t ssz=0;'
' for(int mi=0;mi<MFS_N;mi++){ if(!g_mfs[mi].used) continue; const char* nm=g_mfs[mi].name; int hit=0;'
' for(int z=0;nm[z];z++){ if((nm[z]==\'l\'||nm[z]==\'L\')&&nm[z+1]==\'o\'&&nm[z+2]==\'c\'&&nm[z+3]==\'a\'&&nm[z+4]==\'l\'&&nm[z+5]==\'e\'&&nm[z+6]==\'.\'&&nm[z+7]==\'n\'&&nm[z+8]==\'l\'&&nm[z+9]==\'s\'){hit=1;break;} }'
' if(!hit) continue; src=g_mfs[mi].big?g_mfs[mi].big:g_mfs[mi].data; ssz=g_mfs[mi].big?g_mfs[mi].bigsz:g_mfs[mi].size; if(src&&ssz>=16u) break; src=0;ssz=0; }'
' uint64_t want=ssz?((uint64_t)ssz+0xfffull)&~0xfffull:0x10000ull; if(want<0x1000ull)want=0x1000ull; if(want>0x200000ull)want=0x200000ull;'
' void* page=0; if(g_lx_api&&g_lx_api->sys_mmap) page=g_lx_api->sys_mmap(0,want,3,0x22);'
' if(page&&(uint64_t)(uintptr_t)page>=0x1000ull){ uint8_t* d=(uint8_t*)page; for(uint64_t i=0;i<want;i++) d[i]=0;'
' if(src&&ssz){ uint32_t n=ssz<(uint32_t)want?ssz:(uint32_t)want; for(uint32_t i=0;i<n;i++) d[i]=src[i]; }'
' if(pbase&&(uint64_t)(uintptr_t)pbase>=0x1000ull) *pbase=page;'
' if(plcid&&(uint64_t)(uintptr_t)plcid>=0x1000ull) *plcid=0x409u;'
' if(psz&&(uint64_t)(uintptr_t)psz>=0x1000ull) *psz=ssz?(uint64_t)ssz:0x1000ull;'
' g_lx_result=0; if(g_lx_ser){const char* m="[R312b-NLS base=";while(*m)g_lx_ser(*m++);lxhex((uint64_t)(uintptr_t)page);const char* m2=" sz=";while(*m2)g_lx_ser(*m2++);lxhex(ssz?(uint64_t)ssz:0ull);g_lx_ser(\']\');} }'
' else g_lx_result=0xC0000017ull; }')
if old not in t:
    print("FAIL anchor")
    i=t.find("R312-NLS")
    print(repr(t[i-100:i+200]) if i>=0 else "none")
    sys.exit(1)
p.write_text(t.replace(old,new,1),encoding="utf-8",newline="\n")
print("OK r312b nls locale")
