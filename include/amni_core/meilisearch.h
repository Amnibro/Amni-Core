#ifndef AMNI_CORE_MEILISEARCH_H
#define AMNI_CORE_MEILISEARCH_H
#include <stdint.h>
typedef struct { uint32_t typo_budget; uint32_t queries; uint32_t rejected_typo_budget_exceeded; } amni_ms_t;
void amni_ms_init(amni_ms_t*, uint32_t);
uint32_t amni_ms_query(amni_ms_t*, uint32_t);
#endif
