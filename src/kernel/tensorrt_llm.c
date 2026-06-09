#include "amni_core/tensorrt_llm.h"
void amni_trtl_init(amni_trtl_t* t){ t->n=0u; t->run=0u; t->rejected_engine_hash=0u; }
uint32_t amni_trtl_build(amni_trtl_t* t, uint32_t engine_id, uint32_t build_hash){
  if(t->n>=AMNI_TRTL_MAX) return 0u;
  t->e[t->n].engine_id=engine_id; t->e[t->n].build_hash=build_hash; ++t->n; return 1u;
}
uint32_t amni_trtl_run(amni_trtl_t* t, uint32_t engine_id, uint32_t binary_hash){
  for(uint32_t i=0u;i<t->n;++i){
    if(t->e[i].engine_id==engine_id){
      return (t->e[i].build_hash==binary_hash) ? (++t->run, 1u) : (++t->rejected_engine_hash, 0u);
    }
  }
  ++t->rejected_engine_hash; return 0u;
}
