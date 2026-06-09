#ifndef AMNI_CORE_SONIC_H
#define AMNI_CORE_SONIC_H
#include <stdint.h>
#define AMNI_SN_RING_CAP 16u
typedef struct { uint32_t ring[AMNI_SN_RING_CAP]; uint32_t head; uint32_t tail; uint32_t cap; uint32_t pushed; uint32_t rejected_ring_overflow; } amni_sn_t;
void amni_sn_init(amni_sn_t*, uint32_t);
uint32_t amni_sn_push(amni_sn_t*, uint32_t);
uint32_t amni_sn_pop(amni_sn_t*);
#endif
