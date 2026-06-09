#ifndef AMNI_CORE_NOMIC_EMBED_H
#define AMNI_CORE_NOMIC_EMBED_H
#include <stdint.h>
typedef struct { uint32_t batch_cap; uint32_t embedded; uint32_t rejected_batch_cap; } amni_nmc_t;
void amni_nmc_init(amni_nmc_t* n, uint32_t batch_cap);
uint32_t amni_nmc_embed(amni_nmc_t* n, uint32_t batch_size);
#endif
