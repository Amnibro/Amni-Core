#ifndef AMNI_CORE_GUIDANCE_H
#define AMNI_CORE_GUIDANCE_H
#include <stdint.h>
#define AMNI_GD_MAX 16u
typedef struct { uint32_t grammar_id; uint32_t grammar_hash; } amni_gd_gram_t;
typedef struct { amni_gd_gram_t g[AMNI_GD_MAX]; uint32_t n; uint32_t generated; uint32_t rejected_grammar_hash; } amni_gd_t;
void amni_gd_init(amni_gd_t* g);
uint32_t amni_gd_register(amni_gd_t* g, uint32_t grammar_id, uint32_t grammar_hash);
uint32_t amni_gd_generate(amni_gd_t* g, uint32_t grammar_id, uint32_t observed_hash);
#endif
