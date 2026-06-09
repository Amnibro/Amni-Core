#ifndef AMNI_CORE_VOYAGE_EMBED_H
#define AMNI_CORE_VOYAGE_EMBED_H
#include <stdint.h>
typedef struct { uint32_t expected_dim; uint32_t embedded; uint32_t rejected_dim_mismatch; } amni_voy_t;
void amni_voy_init(amni_voy_t* v, uint32_t expected_dim);
uint32_t amni_voy_embed(amni_voy_t* v, uint32_t observed_dim);
#endif
