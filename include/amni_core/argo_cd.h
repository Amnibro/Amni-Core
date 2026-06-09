#ifndef AMNI_CORE_ARGO_CD_H
#define AMNI_CORE_ARGO_CD_H
#include <stdint.h>
typedef struct { uint32_t wave_cap; uint32_t synced; uint32_t rejected_sync_wave; } amni_acg_t;
void amni_acg_init(amni_acg_t* a, uint32_t wave_cap);
uint32_t amni_acg_sync(amni_acg_t* a, uint32_t wave_idx);
#endif
