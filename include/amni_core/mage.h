#ifndef AMNI_CORE_MAGE_H
#define AMNI_CORE_MAGE_H
#include <stdint.h>
#define AMNI_MG_MAX 32u
typedef struct { uint32_t block_id; uint32_t executed; } amni_mg_blk_t;
typedef struct { amni_mg_blk_t b[AMNI_MG_MAX]; uint32_t n; uint32_t ran; uint32_t rejected_upstream_pending; } amni_mg_t;
void amni_mg_init(amni_mg_t* m);
uint32_t amni_mg_add(amni_mg_t* m, uint32_t block_id);
uint32_t amni_mg_run(amni_mg_t* m, uint32_t block_id, uint32_t upstream_id);
#endif
