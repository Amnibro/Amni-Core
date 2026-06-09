#ifndef AMNI_CORE_SYSLOG_H
#define AMNI_CORE_SYSLOG_H
#include <stdint.h>
#define AMNI_SYSLOG_ENTRIES_MAX 256u
#define AMNI_SYSLOG_MSG_MAX 256u
#define AMNI_SYSLOG_SEV_EMERG 0u
#define AMNI_SYSLOG_SEV_ALERT 1u
#define AMNI_SYSLOG_SEV_CRIT 2u
#define AMNI_SYSLOG_SEV_ERR 3u
#define AMNI_SYSLOG_SEV_WARN 4u
#define AMNI_SYSLOG_SEV_NOTICE 5u
#define AMNI_SYSLOG_SEV_INFO 6u
#define AMNI_SYSLOG_SEV_DEBUG 7u
#define AMNI_SYSLOG_FAC_KERN 0u
#define AMNI_SYSLOG_FAC_USER 1u
#define AMNI_SYSLOG_FAC_MAIL 2u
#define AMNI_SYSLOG_FAC_GUARDIAN 3u
#define AMNI_SYSLOG_FAC_AUTH 4u
#define AMNI_SYSLOG_FAC_NET 5u
#define AMNI_SYSLOG_FAC_APP 6u
typedef struct{
    uint32_t in_use;
    uint32_t severity;
    uint32_t facility;
    uint64_t timestamp_ms;
    uint32_t msg_len;
    char msg[AMNI_SYSLOG_MSG_MAX];
}amni_syslog_entry_t;
typedef struct{
    amni_syslog_entry_t ring[AMNI_SYSLOG_ENTRIES_MAX];
    uint32_t head;
    uint32_t count;
    uint64_t now_ms;
    uint32_t min_severity;
    uint64_t logged;
    uint64_t dropped_filtered;
    uint64_t dropped_overflow;
}amni_syslog_ctx_t;
void amni_syslog_init(amni_syslog_ctx_t* ctx);
void amni_syslog_set_min_severity(amni_syslog_ctx_t* ctx, uint32_t min_sev);
int amni_syslog_log(amni_syslog_ctx_t* ctx, uint32_t facility, uint32_t severity, const char* msg);
uint32_t amni_syslog_count(const amni_syslog_ctx_t* ctx);
const amni_syslog_entry_t* amni_syslog_get(const amni_syslog_ctx_t* ctx, uint32_t index);
uint32_t amni_syslog_search(const amni_syslog_ctx_t* ctx, uint32_t facility_filter, uint32_t max_severity, uint32_t* out_indices, uint32_t cap);
void amni_syslog_advance(amni_syslog_ctx_t* ctx, uint64_t delta_ms);
#endif
