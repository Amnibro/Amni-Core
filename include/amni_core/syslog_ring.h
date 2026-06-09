#ifndef AMNI_CORE_SYSLOG_RING_H
#define AMNI_CORE_SYSLOG_RING_H
#include <stdint.h>
#define AMNI_SLOGRING_MAX 128u
#define AMNI_SLOGRING_MSG_MAX 96u
#define AMNI_SLOGRING_TAG_MAX 24u
typedef struct{
    uint32_t in_use;
    uint32_t severity;
    uint64_t ts_ms;
    char tag[AMNI_SLOGRING_TAG_MAX];
    char msg[AMNI_SLOGRING_MSG_MAX];
}amni_slogring_entry_t;
typedef struct{
    amni_slogring_entry_t entries[AMNI_SLOGRING_MAX];
    uint32_t head;
    uint32_t count;
    uint64_t now_ms;
    uint64_t pushes;
    uint64_t evictions;
    uint64_t rejected_bad_severity;
}amni_slogring_ctx_t;
void amni_slogring_init(amni_slogring_ctx_t* ctx);
void amni_slogring_advance(amni_slogring_ctx_t* ctx, uint64_t delta_ms);
int amni_slogring_push(amni_slogring_ctx_t* ctx, uint32_t severity, const char* tag, const char* msg);
const amni_slogring_entry_t* amni_slogring_at(const amni_slogring_ctx_t* ctx, uint32_t pos);
uint32_t amni_slogring_filter_by_severity(const amni_slogring_ctx_t* ctx, uint32_t max_severity, const amni_slogring_entry_t** out, uint32_t cap);
void amni_slogring_clear(amni_slogring_ctx_t* ctx);
#endif
