#ifndef AMNI_CORE_BIND9_H
#define AMNI_CORE_BIND9_H
#include <stdint.h>
#define AMNI_BIND9_ZONE_MAX 8
#define AMNI_BIND9_REC_MAX 32
#define AMNI_BIND9_NAME_MAX 48
#define AMNI_BIND9_TYPE_A     1u
#define AMNI_BIND9_TYPE_AAAA  2u
#define AMNI_BIND9_TYPE_MX    3u
#define AMNI_BIND9_TYPE_TXT   4u
typedef struct{
    uint32_t in_use;
    char name[AMNI_BIND9_NAME_MAX];
}amni_bind9_zone_t;
typedef struct{
    uint32_t in_use;
    uint32_t zone_idx;
    char name[AMNI_BIND9_NAME_MAX];
    uint32_t type;
    uint32_t ttl;
}amni_bind9_rec_t;
typedef struct{
    amni_bind9_zone_t zones[AMNI_BIND9_ZONE_MAX];
    amni_bind9_rec_t recs[AMNI_BIND9_REC_MAX];
    uint64_t zone_adds;
    uint64_t rec_adds;
    uint64_t queries;
    uint64_t hits;
    uint64_t rejected_bad_type;
    uint64_t rejected_dup_zone;
    uint64_t rejected_no_zone;
    uint64_t rejected_full;
    uint64_t rejected_nxdomain;
}amni_bind9_ctx_t;
void amni_bind9_init(amni_bind9_ctx_t* ctx);
int amni_bind9_zone(amni_bind9_ctx_t* ctx, const char* name);
int amni_bind9_record(amni_bind9_ctx_t* ctx, const char* zone, const char* name, uint32_t type, uint32_t ttl);
int amni_bind9_query(amni_bind9_ctx_t* ctx, const char* name, uint32_t type);
#endif
