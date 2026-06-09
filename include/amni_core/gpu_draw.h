#ifndef AMNI_CORE_GPU_DRAW_H
#define AMNI_CORE_GPU_DRAW_H
#include <stdint.h>
#include "amni_core/pm4.h"
#include "amni_core/sdma.h"
typedef enum{AMNI_GPU_BACKEND_SIM=0,AMNI_GPU_BACKEND_REAL=1}amni_gpu_backend_t;
typedef struct{
    amni_gpu_backend_t backend;
    amni_pm4_ring_t pm4;
    amni_sdma_ring_t sdma;
    uint32_t* fb;
    uint32_t fb_w;
    uint32_t fb_h;
    uint64_t clears;
    uint64_t blits;
}amni_gpu_draw_ctx_t;
void amni_gpu_draw_init(amni_gpu_draw_ctx_t* c, amni_gpu_backend_t be, uint32_t* fb, uint32_t w, uint32_t h);
int amni_gpu_clear(amni_gpu_draw_ctx_t* c, uint32_t rgba);
int amni_gpu_blit(amni_gpu_draw_ctx_t* c, const uint32_t* src, uint32_t* dst, uint32_t bytes);
int amni_gpu_flush(amni_gpu_draw_ctx_t* c);
#endif
