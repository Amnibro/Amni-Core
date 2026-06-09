#include "amni_core/rabbitmq_exchange.h"
void amni_rmqx_init(amni_rmqx_t* r){ r->n_bindings=0u; r->routed=0u; r->rejected_binding_unresolved=0u; }
uint32_t amni_rmqx_bind(amni_rmqx_t* r, uint32_t exchange, uint32_t routing_key, uint32_t queue){
  if(r->n_bindings>=AMNI_RMQX_MAX_BINDINGS) return 0u;
  r->bindings[r->n_bindings].exchange=exchange; r->bindings[r->n_bindings].routing_key=routing_key; r->bindings[r->n_bindings].queue=queue; ++r->n_bindings; return 1u;
}
uint32_t amni_rmqx_route(amni_rmqx_t* r, uint32_t exchange, uint32_t routing_key){
  for(uint32_t i=0u;i<r->n_bindings;++i) if(r->bindings[i].exchange==exchange && r->bindings[i].routing_key==routing_key){ ++r->routed; return r->bindings[i].queue; }
  ++r->rejected_binding_unresolved; return 0u;
}
