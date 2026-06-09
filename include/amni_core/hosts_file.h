#ifndef AMNI_CORE_HOSTS_FILE_H
#define AMNI_CORE_HOSTS_FILE_H
#include <stdint.h>
#define AMNI_HOSTS_MAX 32u
#define AMNI_HOSTS_NAME_MAX 64u
typedef struct{
    uint32_t in_use;
    char hostname[AMNI_HOSTS_NAME_MAX];
    uint32_t ipv4;
}amni_hosts_entry_t;
typedef struct{
    amni_hosts_entry_t entries[AMNI_HOSTS_MAX];
    uint64_t adds;
    uint64_t removes;
    uint64_t resolves;
    uint64_t resolve_hits;
    uint64_t rejected_dup;
}amni_hosts_ctx_t;
void amni_hosts_init(amni_hosts_ctx_t* ctx);
int amni_hosts_add(amni_hosts_ctx_t* ctx, const char* hostname, uint32_t ipv4);
int amni_hosts_remove(amni_hosts_ctx_t* ctx, const char* hostname);
uint32_t amni_hosts_resolve(amni_hosts_ctx_t* ctx, const char* hostname);
uint32_t amni_hosts_count(const amni_hosts_ctx_t* ctx);
#endif
