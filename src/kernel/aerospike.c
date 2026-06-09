#include "amni_core/aerospike.h"
void amni_asp_init(amni_asp_t* a){ a->n_ns=0u; a->ops=0u; a->rejected_ns_forbidden=0u; }
uint32_t amni_asp_create_ns(amni_asp_t* a, uint32_t ns_id, uint32_t allowed_users){
  if(a->n_ns>=AMNI_ASP_MAX_NS) return 0u;
  a->namespaces[a->n_ns].ns_id=ns_id; a->namespaces[a->n_ns].allowed_users=allowed_users; ++a->n_ns; return 1u;
}
uint32_t amni_asp_op(amni_asp_t* a, uint32_t ns_id, uint32_t user_bit){
  for(uint32_t i=0u;i<a->n_ns;++i) if(a->namespaces[i].ns_id==ns_id){
    if(!(a->namespaces[i].allowed_users & user_bit)){ ++a->rejected_ns_forbidden; return 0u; }
    ++a->ops; return 1u;
  }
  ++a->rejected_ns_forbidden; return 0u;
}
