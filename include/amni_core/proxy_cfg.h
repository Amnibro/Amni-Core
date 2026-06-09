#ifndef AMNI_CORE_PROXY_CFG_H
#define AMNI_CORE_PROXY_CFG_H
#include <stdint.h>
#define AMNI_PROXY_HOST_MAX 64u
#define AMNI_PROXY_BYPASS_MAX 8u
#define AMNI_PROXY_BYPASS_ENTRY_MAX 48u
typedef enum{
    AMNI_PROXY_NONE=0,
    AMNI_PROXY_HTTP=1,
    AMNI_PROXY_SOCKS5=2
}amni_proxy_kind_t;
typedef struct{
    amni_proxy_kind_t kind;
    char host[AMNI_PROXY_HOST_MAX];
    uint16_t port;
    uint32_t enabled;
    char bypass[AMNI_PROXY_BYPASS_MAX][AMNI_PROXY_BYPASS_ENTRY_MAX];
    uint32_t bypass_count;
    uint64_t rejected_bad_port;
    uint64_t rejected_no_host;
    uint64_t rejected_dup_bypass;
}amni_proxy_ctx_t;
void amni_proxy_init(amni_proxy_ctx_t* ctx);
int amni_proxy_set(amni_proxy_ctx_t* ctx, amni_proxy_kind_t kind, const char* host, uint16_t port);
int amni_proxy_enable(amni_proxy_ctx_t* ctx, int enabled);
int amni_proxy_add_bypass(amni_proxy_ctx_t* ctx, const char* host);
int amni_proxy_should_bypass(const amni_proxy_ctx_t* ctx, const char* host);
#endif
