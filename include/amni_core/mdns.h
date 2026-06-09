#ifndef AMNI_CORE_MDNS_H
#define AMNI_CORE_MDNS_H
#include <stdint.h>
#define AMNI_MDNS_RECORDS_MAX 32u
#define AMNI_MDNS_NAME_MAX 64u
#define AMNI_MDNS_TXT_MAX 128u
#define AMNI_MDNS_TTL_MIN 1u
#define AMNI_MDNS_TTL_DEFAULT 120u
#define AMNI_MDNS_TYPE_A 1u
#define AMNI_MDNS_TYPE_AAAA 28u
#define AMNI_MDNS_TYPE_PTR 12u
#define AMNI_MDNS_TYPE_SRV 33u
#define AMNI_MDNS_TYPE_TXT 16u
typedef struct{
    uint32_t in_use;
    char name[AMNI_MDNS_NAME_MAX];
    uint32_t type;
    uint32_t ttl_sec;
    uint8_t rdata[AMNI_MDNS_TXT_MAX];
    uint32_t rdata_len;
    uint64_t registered_at_ms;
}amni_mdns_record_t;
typedef struct{
    amni_mdns_record_t records[AMNI_MDNS_RECORDS_MAX];
    uint64_t now_ms;
    uint64_t queries_answered;
    uint64_t rejected_not_local;
    uint64_t rejected_full;
    uint64_t rejected_ttl;
}amni_mdns_ctx_t;
void amni_mdns_init(amni_mdns_ctx_t* ctx);
int amni_mdns_publish(amni_mdns_ctx_t* ctx, const char* name, uint32_t type, uint32_t ttl_sec, const uint8_t* rdata, uint32_t rdata_len);
int amni_mdns_query(amni_mdns_ctx_t* ctx, const char* name, uint32_t type, uint8_t* out, uint32_t cap, uint32_t* out_len);
int amni_mdns_withdraw(amni_mdns_ctx_t* ctx, const char* name, uint32_t type);
uint32_t amni_mdns_record_count(const amni_mdns_ctx_t* ctx);
void amni_mdns_advance(amni_mdns_ctx_t* ctx, uint64_t delta_ms);
#endif
