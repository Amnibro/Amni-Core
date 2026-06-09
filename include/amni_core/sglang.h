#ifndef AMNI_CORE_SGLANG_H
#define AMNI_CORE_SGLANG_H
#include <stdint.h>
#define AMNI_SGL_MAX_PREFIXES 64u
typedef struct { uint32_t hash; uint32_t hits; } amni_sgl_prefix_t;
typedef struct { amni_sgl_prefix_t prefixes[AMNI_SGL_MAX_PREFIXES]; uint32_t n_prefixes; uint32_t hits_total; uint32_t inserts; uint32_t rejected_no_prefix; } amni_sgl_t;
void amni_sgl_init(amni_sgl_t*);
uint32_t amni_sgl_insert(amni_sgl_t*, uint32_t);
uint32_t amni_sgl_lookup(amni_sgl_t*, uint32_t);
#endif
