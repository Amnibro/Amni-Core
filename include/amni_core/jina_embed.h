#ifndef AMNI_CORE_JINA_EMBED_H
#define AMNI_CORE_JINA_EMBED_H
#include <stdint.h>
typedef struct { uint32_t max_tokens; uint32_t embedded; uint32_t rejected_token_cap; } amni_jna_t;
void amni_jna_init(amni_jna_t* j, uint32_t max_tokens);
uint32_t amni_jna_embed(amni_jna_t* j, uint32_t token_count);
#endif
