#include "amni_core/neo4j.h"
void amni_n4j_init(amni_n4j_t* n){ n->n=0u; n->matched=0u; n->rejected_label_unknown=0u; }
uint32_t amni_n4j_register(amni_n4j_t* n, uint32_t label){
  if(n->n>=AMNI_N4J_MAX) return 0u;
  n->labels[n->n]=label; ++n->n; return 1u;
}
uint32_t amni_n4j_match(amni_n4j_t* n, uint32_t label){
  for(uint32_t i=0u;i<n->n;++i){
    if(n->labels[i]==label){ ++n->matched; return 1u; }
  }
  ++n->rejected_label_unknown; return 0u;
}
