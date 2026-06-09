#include "amni_core/datadog_llm.h"
void amni_ddl_init(amni_ddl_t* d, uint32_t cap){ d->n=0u; d->cap=(cap>AMNI_DDL_MAX)?AMNI_DDL_MAX:cap; d->emitted=0u; d->rejected_cardinality_cap=0u; }
uint32_t amni_ddl_emit(amni_ddl_t* d, uint32_t tag_hash){
  for(uint32_t i=0u;i<d->n;++i){ if(d->tags[i]==tag_hash){ ++d->emitted; return 1u; } }
  if(d->n>=d->cap){ ++d->rejected_cardinality_cap; return 0u; }
  d->tags[d->n]=tag_hash; ++d->n; ++d->emitted; return 1u;
}
