#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "amni_core/loader.h"
static void* hostalloc(uint64_t n){return calloc(1,(size_t)n);}
static uint16_t r16(const uint8_t*p){return (uint16_t)(p[0]|(p[1]<<8));}
static uint32_t r32(const uint8_t*p){return (uint32_t)(p[0]|(p[1]<<8)|(p[2]<<16)|((uint32_t)p[3]<<24));}
static uint64_t r64(const uint8_t*p){return (uint64_t)r32(p)|((uint64_t)r32(p+4)<<32);}
int main(int argc,char**argv){
    if(argc<2){printf("usage: %s <pe>\n",argv[0]);return 2;}
    FILE*f=fopen(argv[1],"rb");if(!f){printf("FAIL: cannot open %s\n",argv[1]);return 2;}
    fseek(f,0,SEEK_END);long sz=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t*d=(uint8_t*)malloc((size_t)sz);if(fread(d,1,(size_t)sz,f)!=(size_t)sz){printf("FAIL: read\n");return 2;}
    fclose(f);
    amni_loaded_image_t img;
    if(!amni_pe_load(d,(uint32_t)sz,hostalloc,&img)){printf("FAIL: amni_pe_load returned 0\n");return 1;}
    uint8_t*mem=img.memory_base;uint64_t lb=img.load_base,ms=img.memory_size,ib=img.info.image_base;
    printf("loaded: image_base=0x%llx load_base=0x%llx mem_size=0x%llx entry=0x%llx\n",
        (unsigned long long)ib,(unsigned long long)lb,(unsigned long long)ms,(unsigned long long)img.entry_addr);
    uint32_t pe=r32(d+0x3C);const uint8_t*opt=d+pe+4+20;
    int p32p=(r16(opt+0)==0x20B);uint32_t dd=p32p?112:96;
    uint32_t rva=r32(opt+dd+40),rsz=r32(opt+dd+44);
    printf("reloc dir: rva=0x%x size=%u\n",rva,rsz);
    if(!rva||!rsz){printf("FAIL: test PE has no .reloc (not relocatable)\n");return 1;}
    int total=0,ok=0;
    for(uint32_t o=0;o+8<=rsz;){
        uint32_t prva=r32(mem+rva+o),bsz=r32(mem+rva+o+4);
        if(bsz<8||o+bsz>rsz)break;
        for(uint32_t k=0;k<(bsz-8)/2;k++){
            uint16_t e=r16(mem+rva+o+8+k*2);
            if((e>>12)==10){
                total++;
                uint64_t v=r64(mem+prva+(e&0xFFF));
                if(v>=lb&&v<lb+ms)ok++;
                else printf("  UNRELOCATED DIR64 @rva 0x%x = 0x%llx\n",prva+(e&0xFFF),(unsigned long long)v);
            }
        }
        o+=bsz;
    }
    printf("DIR64 fixups: %d total, %d point into [load_base, load_base+size)\n",total,ok);
    if(total>0&&ok==total){printf("PASS: all base relocations applied correctly\n");return 0;}
    printf("FAIL: relocations missing or incorrect\n");return 1;
}
