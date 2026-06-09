#ifndef AMNI_CORE_IPFS_CLUSTER_H
#define AMNI_CORE_IPFS_CLUSTER_H
#include <stdint.h>
#define AMNI_IPFSC_MAX_PINS 64u
#define AMNI_IPFSC_MIN_REPLICAS 3u
typedef struct { uint32_t cid; uint32_t replicas; } amni_ipfsc_pin_t;
typedef struct { amni_ipfsc_pin_t pins[AMNI_IPFSC_MAX_PINS]; uint32_t n_pins; uint32_t healthy; uint32_t rejected_underreplicated; } amni_ipfsc_t;
void amni_ipfsc_init(amni_ipfsc_t*);
uint32_t amni_ipfsc_pin(amni_ipfsc_t*, uint32_t, uint32_t);
uint32_t amni_ipfsc_health_check(amni_ipfsc_t*);
#endif
