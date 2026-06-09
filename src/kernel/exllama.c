#include "amni_core/exllama.h"
void amni_xl_init(amni_xl_t* x){ x->n=0u; x->infered=0u; x->rejected_quant_dtype=0u; }
uint32_t amni_xl_load(amni_xl_t* x, uint32_t model_id, uint32_t quant_dtype){
  if(x->n>=AMNI_XL_MAX) return 0u;
  x->m[x->n].model_id=model_id; x->m[x->n].quant_dtype=quant_dtype; ++x->n; return 1u;
}
uint32_t amni_xl_infer(amni_xl_t* x, uint32_t model_id, uint32_t kernel_dtype){
  for(uint32_t i=0u;i<x->n;++i){
    if(x->m[i].model_id==model_id){
      return (x->m[i].quant_dtype==kernel_dtype) ? (++x->infered, 1u) : (++x->rejected_quant_dtype, 0u);
    }
  }
  ++x->rejected_quant_dtype; return 0u;
}
