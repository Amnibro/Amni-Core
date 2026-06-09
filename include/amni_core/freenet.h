#ifndef AMNI_CORE_FREENET_H
#define AMNI_CORE_FREENET_H
#include <stdint.h>
#define AMNI_FREENET_SLOTS 256u
typedef struct { uint32_t key; uint32_t valid; } amni_freenet_slot_t;
typedef struct { amni_freenet_slot_t slots[AMNI_FREENET_SLOTS]; uint32_t fetches; uint32_t inserts; uint32_t rejected_htl_zero; } amni_freenet_t;
void amni_freenet_init(amni_freenet_t*);
uint32_t amni_freenet_insert(amni_freenet_t*, uint32_t, uint32_t);
uint32_t amni_freenet_fetch(amni_freenet_t*, uint32_t, uint32_t);
#endif
