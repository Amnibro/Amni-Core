#ifndef AMNI_CORE_TIMESYNCD_H
#define AMNI_CORE_TIMESYNCD_H
#include <stdint.h>
#define AMNI_TIMESYNCD_SERVER_MAX 4u
#define AMNI_TIMESYNCD_HOST_MAX 48u
#define AMNI_TIMESYNCD_POLL_MIN 16u
#define AMNI_TIMESYNCD_POLL_MAX 2048u
typedef struct{
    uint32_t in_use;
    char host[AMNI_TIMESYNCD_HOST_MAX];
}amni_timesyncd_server_t;
typedef struct{
    amni_timesyncd_server_t servers[AMNI_TIMESYNCD_SERVER_MAX];
    uint32_t active_idx;
    uint32_t synced;
    uint32_t poll_interval;
    int64_t offset_ns;
    uint64_t syncs;
    uint64_t fails;
    uint64_t rejected_no_server;
    uint64_t rejected_bad_poll;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_timesyncd_ctx_t;
void amni_timesyncd_init(amni_timesyncd_ctx_t* ctx);
int amni_timesyncd_add_server(amni_timesyncd_ctx_t* ctx, const char* host);
int amni_timesyncd_remove_server(amni_timesyncd_ctx_t* ctx, const char* host);
int amni_timesyncd_set_poll(amni_timesyncd_ctx_t* ctx, uint32_t secs);
int amni_timesyncd_sync(amni_timesyncd_ctx_t* ctx, int64_t offset_ns);
int amni_timesyncd_is_synced(const amni_timesyncd_ctx_t* ctx);
uint32_t amni_timesyncd_server_count(const amni_timesyncd_ctx_t* ctx);
#endif
