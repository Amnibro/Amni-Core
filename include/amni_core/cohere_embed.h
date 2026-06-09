#ifndef AMNI_CORE_COHERE_EMBED_H
#define AMNI_CORE_COHERE_EMBED_H
#include <stdint.h>
#define AMNI_COH_MAX_TOKENS 512u
typedef struct { uint32_t embeds; uint32_t total_tokens; uint32_t rejected_truncate; } amni_coh_t;
void amni_coh_init(amni_coh_t*);
uint32_t amni_coh_embed(amni_coh_t*, uint32_t);
#endif
