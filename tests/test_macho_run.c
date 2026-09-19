#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "amni_core/loader.h"
#include "amni_core/exec.h"
#ifdef _WIN32
extern void* VirtualAlloc(void* addr, unsigned long long size, unsigned long type, unsigned long protect);
static void* hostalloc(uint64_t n){return VirtualAlloc(0,(unsigned long long)n,0x1000|0x2000,0x40);}
#else
#include <sys/mman.h>
static void* hostalloc(uint64_t n){
    void* p = mmap(0, (size_t)n, PROT_READ|PROT_WRITE|PROT_EXEC, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
    return (p == MAP_FAILED) ? NULL : p;
}
#endif
static char g_out[4096];static volatile uint64_t g_outlen=0;
static uint64_t host_write(int fd,const void*buf,uint64_t len){(void)fd;const char*p=(const char*)buf;for(uint64_t i=0;i<len&&g_outlen<sizeof(g_out)-1;i++)g_out[g_outlen++]=p[i];return len;}
static void host_exit(int code){(void)code;}
int main(int argc,char**argv){
    if(argc<2){printf("usage: %s <macho>\n",argv[0]);return 2;}
    FILE*f=fopen(argv[1],"rb");if(!f){printf("FAIL: open\n");return 2;}
    fseek(f,0,SEEK_END);long sz=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t*d=(uint8_t*)malloc((size_t)sz);if(!d||fread(d,1,(size_t)sz,f)!=(size_t)sz){printf("FAIL: read\n");return 2;}
    fclose(f);
    amni_loaded_image_t img;
    if(!amni_macho_load(d,(uint32_t)sz,hostalloc,&img)){printf("FAIL: amni_macho_load\n");return 1;}
    printf("loaded Mach-O: load_base=%p entry=0x%llx span=%llu stack=%llu\n",(void*)img.load_base,(unsigned long long)img.entry_addr,(unsigned long long)img.memory_size,(unsigned long long)img.stack_size);
    if(img.entry_addr<img.load_base||img.entry_addr>=img.load_base+img.memory_size){printf("FAIL: entry outside image\n");return 1;}
    amni_kernel_api_t api;memset(&api,0,sizeof(api));
    api.version=AMNI_API_VERSION;api.table_size=sizeof(api);api.sys_write=host_write;api.sys_exit=host_exit;
    printf("--- executing through macho_load + SysV-bridge + exec pipeline ---\n");
    int code=amni_exec_elf(&img,&api);
    g_out[g_outlen]=0;
    printf("PROGRAM OUTPUT: %s",g_out);
    printf("--- process exited, code=%d ---\n",code);
    const char*want="Mach-O binary execution is WORKING.";
    int found=0;for(uint64_t i=0;i+34<=g_outlen;i++){uint64_t j=0;while(want[j]&&g_out[i+j]==want[j])j++;if(!want[j]){found=1;break;}}
    int ok=(g_outlen>0&&code==0&&found);
    printf("%s\n",ok?"PASS":"FAIL");
    return ok?0:1;
}
