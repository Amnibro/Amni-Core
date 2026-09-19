#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "amni_core/loader.h"
#include "amni_core/exec.h"
#include "amni_core/win32_thunks.h"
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
static uint64_t AMNI_MS_ABI host_write(int fd,const void*buf,uint64_t len){(void)fd;const char*p=(const char*)buf;for(uint64_t i=0;i<len&&g_outlen<sizeof(g_out)-1;i++)g_out[g_outlen++]=p[i];return len;}
int main(int argc,char**argv){
    if(argc<2){printf("usage: %s <pe>\n",argv[0]);return 2;}
    FILE*f=fopen(argv[1],"rb");if(!f){printf("FAIL: open\n");return 2;}
    fseek(f,0,SEEK_END);long sz=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t*d=(uint8_t*)malloc((size_t)sz);if(fread(d,1,(size_t)sz,f)!=(size_t)sz){printf("FAIL: read\n");return 2;}
    fclose(f);
    amni_loaded_image_t img;
    if(!amni_pe_load(d,(uint32_t)sz,hostalloc,&img)){printf("FAIL: amni_pe_load\n");return 1;}
    amni_win32_set_output(host_write);
    amni_win32_set_exit(amni_exec_exit);
    if(!amni_pe_resolve_imports(&img,d,(uint32_t)sz,amni_win32_resolve)){printf("FAIL: resolve\n");return 1;}
    if(!img.info.is_64bit){
        printf("--- %s is PE32/i386: load+reloc+IAT verified (no 32-bit exec on x64 host) ---\n",argv[1]);
        printf("machine=0x%04X sections=%u imports_bound=%u\n",img.info.machine,img.info.section_count,img.info.import_count);
        return (img.info.machine==0x014C && img.info.import_count>0)?0:1;
    }
    printf("--- executing %s through load+reloc+IAT+exec pipeline ---\n",argv[1]);
    int code=amni_exec_pe(&img,(amni_nt_ctx_t*)d);
    g_out[g_outlen]=0;
    printf("PROGRAM OUTPUT: %s",g_out);
    printf("--- process exited, code=%d ---\n",code);
    return (g_outlen>0&&code==0)?0:1;
}
