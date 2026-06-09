#ifndef AMNI_CORE_SQUID_H
#define AMNI_CORE_SQUID_H
#include <stdint.h>
#define AMNI_SQUID_ACL_MAX 8
#define AMNI_SQUID_CACHE_MAX 16
#define AMNI_SQUID_URL_MAX 64
typedef struct{
    uint32_t in_use;
    char host[AMNI_SQUID_URL_MAX];
    uint32_t allow;
}amni_squid_acl_t;
typedef struct{
    uint32_t in_use;
    char url[AMNI_SQUID_URL_MAX];
    uint32_t hits;
}amni_squid_entry_t;
typedef struct{
    amni_squid_acl_t acls[AMNI_SQUID_ACL_MAX];
    amni_squid_entry_t cache[AMNI_SQUID_CACHE_MAX];
    uint64_t acl_adds;
    uint64_t requests;
    uint64_t cache_hits;
    uint64_t cache_misses;
    uint64_t rejected_acl_denied;
    uint64_t rejected_empty;
    uint64_t rejected_full;
    uint64_t rejected_dup_acl;
}amni_squid_ctx_t;
void amni_squid_init(amni_squid_ctx_t* ctx);
int amni_squid_acl(amni_squid_ctx_t* ctx, const char* host, uint32_t allow);
int amni_squid_fetch(amni_squid_ctx_t* ctx, const char* host, const char* url);
#endif
