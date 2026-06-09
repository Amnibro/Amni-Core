#ifndef AMNI_CORE_TOR_H
#define AMNI_CORE_TOR_H
#include <stdint.h>
#define AMNI_TOR_MAX_CIRCUITS 16u
#define AMNI_TOR_HOPS 3u
#define AMNI_TOR_MAX_RELAYS 32u
typedef struct { uint32_t relays[AMNI_TOR_HOPS]; uint32_t n_relays; uint32_t built; } amni_tor_circ_t;
typedef struct { amni_tor_circ_t circuits[AMNI_TOR_MAX_CIRCUITS]; uint32_t n_circuits; uint32_t relay_registry[AMNI_TOR_MAX_RELAYS]; uint32_t n_relays; uint32_t extends_ok; uint32_t rejected_relay_unknown; } amni_tor_t;
void amni_tor_init(amni_tor_t*);
uint32_t amni_tor_register_relay(amni_tor_t*, uint32_t);
uint32_t amni_tor_new_circuit(amni_tor_t*);
uint32_t amni_tor_extend(amni_tor_t*, uint32_t, uint32_t);
#endif
