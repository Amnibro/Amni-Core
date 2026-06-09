#ifndef AMNI_CORE_LLAMA_CPP_H
#define AMNI_CORE_LLAMA_CPP_H
#include <stdint.h>
#define AMNI_LCPP_MAX_CTX 2048u
typedef struct { uint32_t n_ctx; uint32_t tokens_used; uint32_t tokens_generated; uint32_t rejected_ctx_overflow; } amni_lcpp_t;
void amni_lcpp_init(amni_lcpp_t*, uint32_t);
uint32_t amni_lcpp_eval(amni_lcpp_t*, uint32_t);
uint32_t amni_lcpp_reset(amni_lcpp_t*);
#endif
