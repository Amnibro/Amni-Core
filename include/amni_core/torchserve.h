#ifndef AMNI_CORE_TORCHSERVE_H
#define AMNI_CORE_TORCHSERVE_H
#include <stdint.h>
#define AMNI_TSS_MAX 16u
typedef struct { uint32_t worker_id; uint32_t healthy; } amni_tss_worker_t;
typedef struct { amni_tss_worker_t w[AMNI_TSS_MAX]; uint32_t n; uint32_t min_alive; uint32_t dispatched; uint32_t rejected_pool_unhealthy; } amni_tss_t;
void amni_tss_init(amni_tss_t* t, uint32_t min_alive);
uint32_t amni_tss_register(amni_tss_t* t, uint32_t worker_id, uint32_t healthy);
uint32_t amni_tss_dispatch(amni_tss_t* t);
#endif
