#include "amni_core/splade_index.h"
void amni_spl_init(amni_spl_t* s, uint32_t nnz_cap){ s->nnz_cap=nnz_cap; s->indexed=0u; s->rejected_nnz_exceeded=0u; }
uint32_t amni_spl_index(amni_spl_t* s, uint32_t observed_nnz){
  return (observed_nnz<=s->nnz_cap) ? (++s->indexed, 1u) : (++s->rejected_nnz_exceeded, 0u);
}
