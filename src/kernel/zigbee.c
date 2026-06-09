#include "amni_core/zigbee.h"
void amni_zigbee_init(amni_zigbee_t* z){ z->n_eps=0u; z->n_binds=0u; z->cmds_sent=0u; z->rejected_not_bound=0u; }
uint32_t amni_zigbee_join(amni_zigbee_t* z, uint32_t addr, uint32_t profile){
  if(z->n_eps>=AMNI_ZIGBEE_MAX_EPS) return 0u;
  amni_zigbee_ep_t* e=&z->eps[z->n_eps++]; e->addr=addr; e->profile=profile; return 1u;
}
uint32_t amni_zigbee_bind(amni_zigbee_t* z, uint32_t src, uint32_t dst, uint32_t cluster){
  if(z->n_binds>=AMNI_ZIGBEE_MAX_BINDS) return 0u;
  amni_zigbee_bind_t* b=&z->binds[z->n_binds++]; b->src=src; b->dst=dst; b->cluster=cluster; return 1u;
}
uint32_t amni_zigbee_send_cluster(amni_zigbee_t* z, uint32_t src, uint32_t dst, uint32_t cluster){
  for(uint32_t i=0u;i<z->n_binds;++i){ amni_zigbee_bind_t* b=&z->binds[i];
    if(b->src==src && b->dst==dst && b->cluster==cluster){ ++z->cmds_sent; return 1u; }
  }
  ++z->rejected_not_bound; return 0u;
}
