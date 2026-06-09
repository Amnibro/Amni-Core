#include <string.h>
#include "amni_core/gpu_draw.h"
void amni_gpu_draw_init(amni_gpu_draw_ctx_t* c, amni_gpu_backend_t be, uint32_t* fb, uint32_t w, uint32_t h){
    if(!c)return;
    c->backend=be;
    c->fb=fb;c->fb_w=w;c->fb_h=h;
    c->clears=0;c->blits=0;
    amni_pm4_ring_init(&c->pm4);
    amni_sdma_ring_init(&c->sdma);
}
int amni_gpu_clear(amni_gpu_draw_ctx_t* c, uint32_t rgba){
    if(!c)return 0;
    if(c->backend==AMNI_GPU_BACKEND_SIM&&c->fb){
        uint32_t n=c->fb_w*c->fb_h;
        for(uint32_t i=0;i<n;i++)c->fb[i]=rgba;
        c->clears++;
        return 1;
    }
    int ok=amni_pm4_write_clear(&c->pm4,rgba);
    if(ok)c->clears++;
    return ok;
}
int amni_gpu_blit(amni_gpu_draw_ctx_t* c, const uint32_t* src, uint32_t* dst, uint32_t bytes){
    if(!c||!src||!dst||bytes==0u)return 0;
    if(c->backend==AMNI_GPU_BACKEND_SIM){
        memcpy(dst,src,bytes);
        c->blits++;
        return 1;
    }
    int ok=amni_sdma_copy_linear(&c->sdma,(uint64_t)(uintptr_t)src,(uint64_t)(uintptr_t)dst,bytes);
    if(ok)c->blits++;
    return ok;
}
int amni_gpu_flush(amni_gpu_draw_ctx_t* c){
    if(!c)return 0;
    int a=amni_pm4_submit(&c->pm4);
    int b=amni_sdma_submit(&c->sdma);
    return (a&&b)?1:0;
}
