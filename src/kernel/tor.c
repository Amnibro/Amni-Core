#include "amni_core/tor.h"
static uint32_t amto_has(amni_tor_t* t, uint32_t rid){ for(uint32_t i=0u;i<t->n_relays;++i) if(t->relay_registry[i]==rid) return 1u; return 0u; }
void amni_tor_init(amni_tor_t* t){ t->n_circuits=0u; t->n_relays=0u; t->extends_ok=0u; t->rejected_relay_unknown=0u; }
uint32_t amni_tor_register_relay(amni_tor_t* t, uint32_t rid){
  if(t->n_relays>=AMNI_TOR_MAX_RELAYS) return 0u;
  t->relay_registry[t->n_relays++]=rid; return 1u;
}
uint32_t amni_tor_new_circuit(amni_tor_t* t){
  if(t->n_circuits>=AMNI_TOR_MAX_CIRCUITS) return 0u;
  amni_tor_circ_t* c=&t->circuits[t->n_circuits++]; c->n_relays=0u; c->built=0u; return 1u;
}
uint32_t amni_tor_extend(amni_tor_t* t, uint32_t cix, uint32_t rid){
  if(cix>=t->n_circuits) return 0u; amni_tor_circ_t* c=&t->circuits[cix];
  if(!amto_has(t,rid)){ ++t->rejected_relay_unknown; return 0u; }
  if(c->n_relays>=AMNI_TOR_HOPS) return 0u;
  c->relays[c->n_relays++]=rid; ++t->extends_ok;
  if(c->n_relays==AMNI_TOR_HOPS) c->built=1u;
  return 1u;
}
