#include "amni_core/keydb.h"
void amni_kdb_init(amni_kdb_t* k){ k->n_listeners=0u; k->notified=0u; k->rejected_listener_missing=0u; }
uint32_t amni_kdb_subscribe(amni_kdb_t* k, uint32_t pattern, uint32_t listener_id){
  if(k->n_listeners>=AMNI_KDB_MAX_LISTENERS) return 0u;
  k->listeners[k->n_listeners].pattern=pattern; k->listeners[k->n_listeners].listener_id=listener_id; ++k->n_listeners; return 1u;
}
uint32_t amni_kdb_notify(amni_kdb_t* k, uint32_t pattern){
  uint32_t matched=0u;
  for(uint32_t i=0u;i<k->n_listeners;++i) if(k->listeners[i].pattern==pattern){ ++matched; ++k->notified; }
  if(!matched){ ++k->rejected_listener_missing; return 0u; }
  return matched;
}
