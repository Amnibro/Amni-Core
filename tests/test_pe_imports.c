#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "amni_core/loader.h"
static void* hostalloc(uint64_t n){return calloc(1,(size_t)n);}
static int g_n=0;static char g_names[64][80];
static uint64_t myresolve(const char*dll,const char*func){
    if(g_n<64)snprintf(g_names[g_n],80,"%s!%s",dll,func);
    g_n++;
    return 0xCAFE0000ull+(uint64_t)g_n;
}
static int contains(const char*h,const char*n){for(int i=0;h[i];i++){int j=0;while(n[j]&&h[i+j]==n[j])j++;if(!n[j])return 1;}return 0;}
static uint16_t r16(const uint8_t*p){return (uint16_t)(p[0]|(p[1]<<8));}
static uint32_t r32(const uint8_t*p){return (uint32_t)(p[0]|(p[1]<<8)|(p[2]<<16)|((uint32_t)p[3]<<24));}
static uint64_t r64(const uint8_t*p){return (uint64_t)r32(p)|((uint64_t)r32(p+4)<<32);}
int main(int argc,char**argv){
    if(argc<2){printf("usage: %s <pe>\n",argv[0]);return 2;}
    FILE*f=fopen(argv[1],"rb");if(!f){printf("FAIL: open\n");return 2;}
    fseek(f,0,SEEK_END);long sz=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t*d=(uint8_t*)malloc((size_t)sz);if(fread(d,1,(size_t)sz,f)!=(size_t)sz){printf("FAIL: read\n");return 2;}
    fclose(f);
    amni_loaded_image_t img;
    if(!amni_pe_load(d,(uint32_t)sz,hostalloc,&img)){printf("FAIL: amni_pe_load\n");return 1;}
    if(!amni_pe_resolve_imports(&img,d,(uint32_t)sz,myresolve)){printf("FAIL: amni_pe_resolve_imports\n");return 1;}
    printf("imports bound (import_count): %u\n",img.info.import_count);
    for(int i=0;i<g_n;i++)printf("  resolved: %s\n",g_names[i]);
    uint8_t*mem=img.memory_base;uint64_t total=img.memory_size;
    uint32_t pe=r32(d+0x3c);const uint8_t*opt=d+pe+4+20;
    int p32p=(r16(opt)==0x20b);uint32_t dd=p32p?112:96;
    uint32_t imp=r32(opt+dd+8);
    int slots=0,ok=0;
    for(uint32_t di=0;di<64;di++){
        const uint8_t*desc=mem+imp+di*20;
        uint32_t ilt=r32(desc+0),nm=r32(desc+12),iat=r32(desc+16);
        if(!ilt&&!nm&&!iat)break;
        uint32_t lookup=ilt?ilt:iat;
        for(uint32_t k=0;k<4096;k++){
            if((uint64_t)lookup+k*8+8>total)break;
            uint64_t t=r64(mem+lookup+k*8);
            if(!t)break;
            uint64_t v=r64(mem+iat+k*8);
            slots++;
            if(v>=0xCAFE0000ull&&v<0xCAFE0000ull+1000)ok++;
            else printf("  UNBOUND IAT slot %u = 0x%llx\n",k,(unsigned long long)v);
        }
    }
    int names_ok=0;
    for(int i=0;i<g_n;i++)if(contains(g_names[i],"GetStdHandle")||contains(g_names[i],"WriteFile")||contains(g_names[i],"ExitProcess"))names_ok++;
    printf("IAT slots: %d total, %d bound to resolver sentinels; expected names found: %d\n",slots,ok,names_ok);
    if(slots>0&&ok==slots&&names_ok>=3&&img.info.import_count==(uint32_t)slots){printf("PASS: import table parsed and IAT fully bound\n");return 0;}
    printf("FAIL\n");return 1;
}
