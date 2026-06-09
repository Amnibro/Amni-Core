#include "amni_core/tiktoken.h"
void amni_tik_init(amni_tik_t* t){ t->n_tokens=0u; t->encoded=0u; t->decoded=0u; t->rejected_unknown_token=0u; }
uint32_t amni_tik_encode(amni_tik_t* t, uint32_t byte){
  if(byte>=AMNI_TIK_VOCAB){ ++t->rejected_unknown_token; return 0u; }
  if(t->n_tokens>=AMNI_TIK_MAX_TOKENS) return 0u;
  t->tokens[t->n_tokens++]=byte; ++t->encoded; return 1u;
}
uint32_t amni_tik_decode(amni_tik_t* t, uint32_t tok_id){
  if(tok_id>=AMNI_TIK_VOCAB){ ++t->rejected_unknown_token; return 0u; }
  ++t->decoded; return 1u;
}
