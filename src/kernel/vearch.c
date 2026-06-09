#include "amni_core/vearch.h"
void amni_vea_init(amni_vea_t* v){ v->n=0u; v->allocated=0u; v->rejected_partitions_exceeded=0u; }
uint32_t amni_vea_create(amni_vea_t* v, uint32_t space_id, uint32_t max_partitions){
  if(v->n>=AMNI_VEA_MAX) return 0u;
  v->s[v->n].space_id=space_id; v->s[v->n].partitions=0u; v->s[v->n].max_partitions=max_partitions; ++v->n; return 1u;
}
uint32_t amni_vea_alloc(amni_vea_t* v, uint32_t space_id){
  for(uint32_t i=0u;i<v->n;++i){
    if(v->s[i].space_id==space_id){
      if(v->s[i].partitions>=v->s[i].max_partitions){ ++v->rejected_partitions_exceeded; return 0u; }
      ++v->s[i].partitions; ++v->allocated; return 1u;
    }
  }
  ++v->rejected_partitions_exceeded; return 0u;
}
