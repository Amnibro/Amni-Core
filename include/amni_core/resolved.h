#ifndef AMNI_CORE_RESOLVED_H
#define AMNI_CORE_RESOLVED_H
#include <stdint.h>
#define AMNI_RESOLVED_MAX 16u
#define AMNI_RESOLVED_NAME_MAX 64u
typedef struct{
    uint32_t in_use;
    uint32_t ipv4;
    uint32_t ttl_remaining;
    uint64_t age;
    char name[AMNI_RESOLVED_NAME_MAX];
}amni_resolved_entry_t;
typedef struct{
    amni_resolved_entry_t entries[AMNI_RESOLVED_MAX];
    uint64_t tick;
    uint64_t hits;
    uint64_t misses;
    uint64_t evictions;
    uint64_t inserts;
    uint64_t expiries;
    uint64_t rejected_bad_name;
    uint64_t rejected_bad_ttl;
}amni_resolved_ctx_t;
void amni_resolved_init(amni_resolved_ctx_t* ctx);
int amni_resolved_insert(amni_resolved_ctx_t* ctx, const char* name, uint32_t ipv4, uint32_t ttl);
uint32_t amni_resolved_query(amni_resolved_ctx_t* ctx, const char* name);
void amni_resolved_tick(amni_resolved_ctx_t* ctx, uint32_t secs);
uint32_t amni_resolved_count(const amni_resolved_ctx_t* ctx);
#endif
