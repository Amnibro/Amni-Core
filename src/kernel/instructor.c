#include "amni_core/instructor.h"
void amni_ins_init(amni_ins_t* i){ i->n=0u; i->validated=0u; i->rejected_schema_mismatch=0u; }
uint32_t amni_ins_register(amni_ins_t* i, uint32_t schema_id, uint32_t schema_hash){
  if(i->n>=AMNI_INS_MAX) return 0u;
  i->s[i->n].schema_id=schema_id; i->s[i->n].schema_hash=schema_hash; ++i->n; return 1u;
}
uint32_t amni_ins_validate(amni_ins_t* i, uint32_t schema_id, uint32_t observed_hash){
  for(uint32_t k=0u;k<i->n;++k){
    if(i->s[k].schema_id==schema_id){
      return (i->s[k].schema_hash==observed_hash) ? (++i->validated, 1u) : (++i->rejected_schema_mismatch, 0u);
    }
  }
  ++i->rejected_schema_mismatch; return 0u;
}
