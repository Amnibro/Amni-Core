#ifndef AMNI_CORE_MTA_H
#define AMNI_CORE_MTA_H
#include <stdint.h>
#define AMNI_MTA_MAX 32u
#define AMNI_MTA_ADDR_MAX 48u
#define AMNI_MTA_SUBJECT_MAX 64u
#define AMNI_MTA_RETRY_MAX 3u
typedef enum{
    AMNI_MTA_QUEUED=0,
    AMNI_MTA_SENT=1,
    AMNI_MTA_DEAD=2
}amni_mta_state_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char from[AMNI_MTA_ADDR_MAX];
    char to[AMNI_MTA_ADDR_MAX];
    char subject[AMNI_MTA_SUBJECT_MAX];
    uint32_t attempts;
    amni_mta_state_t state;
}amni_mta_msg_t;
typedef struct{
    amni_mta_msg_t msgs[AMNI_MTA_MAX];
    uint32_t next_id;
    uint64_t enqueues;
    uint64_t sends;
    uint64_t retries;
    uint64_t dead_letters;
    uint64_t rejected_empty;
    uint64_t rejected_full;
}amni_mta_ctx_t;
void amni_mta_init(amni_mta_ctx_t* ctx);
uint32_t amni_mta_enqueue(amni_mta_ctx_t* ctx, const char* from, const char* to, const char* subject);
int amni_mta_send_next(amni_mta_ctx_t* ctx, int succeed);
amni_mta_msg_t* amni_mta_find(amni_mta_ctx_t* ctx, uint32_t id);
uint32_t amni_mta_queued_count(const amni_mta_ctx_t* ctx);
#endif
