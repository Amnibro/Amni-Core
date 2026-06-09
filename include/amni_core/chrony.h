#ifndef AMNI_CORE_CHRONY_H
#define AMNI_CORE_CHRONY_H
#include <stdint.h>
#define AMNI_CHRONY_MAX 8
#define AMNI_CHRONY_ADDR_MAX 48
typedef struct{
    uint32_t in_use;
    char addr[AMNI_CHRONY_ADDR_MAX];
    uint32_t stratum;
    int64_t offset_ns;
    uint32_t reachable;
    uint32_t selected;
}amni_chrony_src_t;
typedef struct{
    amni_chrony_src_t sources[AMNI_CHRONY_MAX];
    int64_t last_offset_ns;
    uint64_t adds;
    uint64_t updates;
    uint64_t selects;
    uint64_t rejected_bad_stratum;
    uint64_t rejected_dup_source;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_chrony_ctx_t;
void amni_chrony_init(amni_chrony_ctx_t* ctx);
int amni_chrony_add(amni_chrony_ctx_t* ctx, const char* addr);
int amni_chrony_update(amni_chrony_ctx_t* ctx, const char* addr, uint32_t stratum, int64_t offset_ns, uint32_t reachable);
int amni_chrony_select_best(amni_chrony_ctx_t* ctx);
uint32_t amni_chrony_count(const amni_chrony_ctx_t* ctx);
#endif
