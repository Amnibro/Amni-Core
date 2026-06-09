#ifndef AMNI_CORE_MEMCACHED_H
#define AMNI_CORE_MEMCACHED_H
#include <stdint.h>
#define AMNI_MC_MAX_CLASSES 8u
typedef struct { uint32_t class_id; uint32_t max_size; } amni_mc_slab_t;
typedef struct { amni_mc_slab_t slabs[AMNI_MC_MAX_CLASSES]; uint32_t n_slabs; uint32_t stored; uint32_t rejected_slab_oversize; } amni_mc_t;
void amni_mc_init(amni_mc_t*);
uint32_t amni_mc_register_slab(amni_mc_t*, uint32_t, uint32_t);
uint32_t amni_mc_store(amni_mc_t*, uint32_t, uint32_t);
#endif
