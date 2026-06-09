#ifndef AMNI_CORE_OPENAI_EMBED_H
#define AMNI_CORE_OPENAI_EMBED_H
#include <stdint.h>
#define AMNI_OAI_BUDGET 100u
typedef struct { uint32_t budget_remaining; uint32_t requests; uint32_t rejected_rate_limit; } amni_oai_t;
void amni_oai_init(amni_oai_t*);
uint32_t amni_oai_embed(amni_oai_t*);
uint32_t amni_oai_replenish(amni_oai_t*, uint32_t);
#endif
