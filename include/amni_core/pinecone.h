#ifndef AMNI_CORE_PINECONE_H
#define AMNI_CORE_PINECONE_H
#include <stdint.h>
#define AMNI_PCN_MAX 16u
typedef struct { uint32_t ns_id; uint32_t quota; uint32_t used; } amni_pcn_ns_t;
typedef struct { amni_pcn_ns_t n[AMNI_PCN_MAX]; uint32_t cnt; uint32_t upserted; uint32_t rejected_quota_exhausted; } amni_pcn_t;
void amni_pcn_init(amni_pcn_t* p);
uint32_t amni_pcn_create(amni_pcn_t* p, uint32_t ns_id, uint32_t quota);
uint32_t amni_pcn_upsert(amni_pcn_t* p, uint32_t ns_id);
#endif
