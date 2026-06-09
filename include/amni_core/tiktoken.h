#ifndef AMNI_CORE_TIKTOKEN_H
#define AMNI_CORE_TIKTOKEN_H
#include <stdint.h>
#define AMNI_TIK_VOCAB 256u
#define AMNI_TIK_MAX_TOKENS 32u
typedef struct { uint32_t tokens[AMNI_TIK_MAX_TOKENS]; uint32_t n_tokens; uint32_t encoded; uint32_t decoded; uint32_t rejected_unknown_token; } amni_tik_t;
void amni_tik_init(amni_tik_t*);
uint32_t amni_tik_encode(amni_tik_t*, uint32_t);
uint32_t amni_tik_decode(amni_tik_t*, uint32_t);
#endif
