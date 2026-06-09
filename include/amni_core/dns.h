#ifndef AMNI_CORE_DNS_H
#define AMNI_CORE_DNS_H
#include <stdint.h>

#define AMNI_DNS_MAX_CACHE    64u
#define AMNI_DNS_NAME_LEN     64u
#define AMNI_DNS_QUERY_MAX    256u

/* DNS record types */
#define AMNI_DNS_TYPE_A     1u
#define AMNI_DNS_TYPE_AAAA  28u
#define AMNI_DNS_TYPE_CNAME 5u

/* DNS cache entry */
typedef struct {
    char name[AMNI_DNS_NAME_LEN];
    uint32_t ip;
    uint32_t ttl;
    uint64_t timestamp;
    uint8_t  valid;
} amni_dns_entry_t;

/* DNS context */
typedef struct {
    amni_dns_entry_t cache[AMNI_DNS_MAX_CACHE];
    uint32_t cache_count;
    uint32_t server_ip;     /* DNS server address */
    uint16_t next_txid;
} amni_dns_ctx_t;

void amni_dns_init(amni_dns_ctx_t* ctx, uint32_t server_ip);
int amni_dns_cache_insert(amni_dns_ctx_t* ctx, const char* name,
                          uint32_t ip, uint32_t ttl, uint64_t ts);
int amni_dns_cache_lookup(amni_dns_ctx_t* ctx, const char* name, uint32_t* ip_out);
int amni_dns_build_query(amni_dns_ctx_t* ctx, const char* name,
                         uint8_t* buf, uint32_t buf_size, uint32_t* out_len);
int amni_dns_parse_response(amni_dns_ctx_t* ctx, const uint8_t* data, uint32_t len,
                            uint32_t* ip_out);
void amni_dns_cache_expire(amni_dns_ctx_t* ctx, uint64_t current_time);

#endif
