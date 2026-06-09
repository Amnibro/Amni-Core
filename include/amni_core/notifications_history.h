#ifndef AMNI_CORE_NOTIFICATIONS_HISTORY_H
#define AMNI_CORE_NOTIFICATIONS_HISTORY_H
#include <stdint.h>
#define AMNI_NHIST_MAX 64u
#define AMNI_NHIST_APP_MAX 32u
#define AMNI_NHIST_BODY_MAX 128u
#define AMNI_NHIST_SEV_MAX 4u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char app[AMNI_NHIST_APP_MAX];
    char body[AMNI_NHIST_BODY_MAX];
    uint32_t severity;
    uint64_t ts_ms;
}amni_nhist_entry_t;
typedef struct{
    amni_nhist_entry_t entries[AMNI_NHIST_MAX];
    uint32_t head;
    uint32_t count;
    uint32_t next_id;
    uint64_t now_ms;
    uint64_t pushed;
    uint64_t evicted;
    uint64_t rejected_bad_severity;
}amni_nhist_ctx_t;
void amni_nhist_init(amni_nhist_ctx_t* ctx);
void amni_nhist_advance(amni_nhist_ctx_t* ctx, uint64_t delta_ms);
uint32_t amni_nhist_push(amni_nhist_ctx_t* ctx, const char* app, const char* body, uint32_t severity);
uint32_t amni_nhist_filter_by_app(const amni_nhist_ctx_t* ctx, const char* app, uint32_t* out_ids, uint32_t out_max);
const amni_nhist_entry_t* amni_nhist_find(const amni_nhist_ctx_t* ctx, uint32_t id);
void amni_nhist_clear(amni_nhist_ctx_t* ctx);
#endif
