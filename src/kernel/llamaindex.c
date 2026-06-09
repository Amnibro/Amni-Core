#include "amni_core/llamaindex.h"
void amni_lli_init(amni_lli_t* l){ l->n_indexes=0u; l->queries=0u; l->rejected_no_index=0u; }
uint32_t amni_lli_create_index(amni_lli_t* l, uint32_t id){
  if(l->n_indexes>=AMNI_LLI_MAX_INDEXES) return 0u;
  amni_lli_index_t* ix=&l->indexes[l->n_indexes++]; ix->id=id; ix->n_docs=0u; return 1u;
}
uint32_t amni_lli_add_doc(amni_lli_t* l, uint32_t iix){
  if(iix>=l->n_indexes) return 0u;
  if(l->indexes[iix].n_docs>=AMNI_LLI_MAX_DOCS) return 0u;
  ++l->indexes[iix].n_docs; return 1u;
}
uint32_t amni_lli_query(amni_lli_t* l, uint32_t iix){
  if(iix>=l->n_indexes){ ++l->rejected_no_index; return 0u; }
  if(l->indexes[iix].n_docs==0u){ ++l->rejected_no_index; return 0u; }
  ++l->queries; return 1u;
}
