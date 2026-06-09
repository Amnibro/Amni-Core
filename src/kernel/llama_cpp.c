#include "amni_core/llama_cpp.h"
void amni_lcpp_init(amni_lcpp_t* l, uint32_t n_ctx){ l->n_ctx=(n_ctx>AMNI_LCPP_MAX_CTX)?AMNI_LCPP_MAX_CTX:n_ctx; l->tokens_used=0u; l->tokens_generated=0u; l->rejected_ctx_overflow=0u; }
uint32_t amni_lcpp_eval(amni_lcpp_t* l, uint32_t n_tokens){
  if(l->tokens_used+n_tokens>l->n_ctx){ ++l->rejected_ctx_overflow; return 0u; }
  l->tokens_used+=n_tokens; ++l->tokens_generated; return 1u;
}
uint32_t amni_lcpp_reset(amni_lcpp_t* l){ l->tokens_used=0u; return 1u; }
