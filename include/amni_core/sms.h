#ifndef AMNI_CORE_SMS_H
#define AMNI_CORE_SMS_H
#include <stdint.h>
#define AMNI_SMS_MAX 16u
#define AMNI_SMS_ADDR_MAX 20u
#define AMNI_SMS_BODY_MAX 160u
#define AMNI_SMS_STATE_PENDING 0u
#define AMNI_SMS_STATE_SENT    1u
#define AMNI_SMS_STATE_FAILED  2u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t state;
    char to[AMNI_SMS_ADDR_MAX];
    char body[AMNI_SMS_BODY_MAX];
}amni_sms_msg_t;
typedef struct{
    amni_sms_msg_t msgs[AMNI_SMS_MAX];
    uint32_t next_id;
    uint64_t enqueues;
    uint64_t sends;
    uint64_t fails;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_addr;
    uint64_t rejected_body_too_long;
    uint64_t rejected_empty_body;
}amni_sms_ctx_t;
void amni_sms_init(amni_sms_ctx_t* ctx);
uint32_t amni_sms_enqueue(amni_sms_ctx_t* ctx, const char* to, const char* body);
int amni_sms_mark_sent(amni_sms_ctx_t* ctx, uint32_t id);
int amni_sms_mark_failed(amni_sms_ctx_t* ctx, uint32_t id);
uint32_t amni_sms_pending_count(const amni_sms_ctx_t* ctx);
uint32_t amni_sms_count(const amni_sms_ctx_t* ctx);
#endif
