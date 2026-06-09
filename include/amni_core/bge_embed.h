#ifndef AMNI_CORE_BGE_EMBED_H
#define AMNI_CORE_BGE_EMBED_H
#include <stdint.h>
#define AMNI_BGEE_TARGET 1000000u
#define AMNI_BGEE_TOL    5000u
typedef struct { uint32_t normalized; uint32_t rejected_not_normalized; } amni_bgee_t;
void amni_bgee_init(amni_bgee_t* b);
uint32_t amni_bgee_embed(amni_bgee_t* b, uint32_t norm_sq_x1e6);
#endif
