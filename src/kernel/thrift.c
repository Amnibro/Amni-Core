#include "amni_core/thrift.h"
void amni_thrift_init(amni_thrift_t* t){ t->n_schemas=0u; t->accepted=0u; t->rejected_schema_version=0u; }
uint32_t amni_thrift_register(amni_thrift_t* t, uint32_t schema_id, uint32_t version){
  if(t->n_schemas>=AMNI_THRIFT_MAX_SCHEMAS) return 0u;
  t->schemas[t->n_schemas].schema_id=schema_id; t->schemas[t->n_schemas].version=version; ++t->n_schemas; return 1u;
}
uint32_t amni_thrift_call(amni_thrift_t* t, uint32_t schema_id, uint32_t version){
  for(uint32_t i=0u;i<t->n_schemas;++i) if(t->schemas[i].schema_id==schema_id){
    if(t->schemas[i].version!=version){ ++t->rejected_schema_version; return 0u; }
    ++t->accepted; return 1u;
  }
  ++t->rejected_schema_version; return 0u;
}
