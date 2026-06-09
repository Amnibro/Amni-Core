#ifndef AMNI_CORE_GTE_EMBED_H
#define AMNI_CORE_GTE_EMBED_H
#include <stdint.h>
typedef struct { uint32_t max_stages; uint32_t embedded; uint32_t rejected_stage_overflow; } amni_gte_t;
void amni_gte_init(amni_gte_t* g, uint32_t max_stages);
uint32_t amni_gte_embed(amni_gte_t* g, uint32_t stage_count);
#endif
