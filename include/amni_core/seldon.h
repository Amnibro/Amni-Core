#ifndef AMNI_CORE_SELDON_H
#define AMNI_CORE_SELDON_H
#include <stdint.h>
#define AMNI_SLD_MAX 16u
typedef struct { uint32_t dep_id; uint32_t split_a; uint32_t split_b; } amni_sld_dep_t;
typedef struct { amni_sld_dep_t d[AMNI_SLD_MAX]; uint32_t n; uint32_t configured; uint32_t rejected_split_not_100; } amni_sld_t;
void amni_sld_init(amni_sld_t* s);
uint32_t amni_sld_configure(amni_sld_t* s, uint32_t dep_id, uint32_t split_a, uint32_t split_b);
#endif
