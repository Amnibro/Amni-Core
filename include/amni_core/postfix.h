#ifndef AMNI_CORE_POSTFIX_H
#define AMNI_CORE_POSTFIX_H
#include <stdint.h>
#define AMNI_POSTFIX_QUEUE_MAX 16
#define AMNI_POSTFIX_ADDR_MAX 48
#define AMNI_POSTFIX_RELAY_MAX 8
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char from[AMNI_POSTFIX_ADDR_MAX];
    char to[AMNI_POSTFIX_ADDR_MAX];
    uint64_t size;
    uint32_t delivered;
}amni_postfix_msg_t;
typedef struct{
    uint32_t in_use;
    char domain[AMNI_POSTFIX_ADDR_MAX];
}amni_postfix_relay_t;
typedef struct{
    amni_postfix_msg_t queue[AMNI_POSTFIX_QUEUE_MAX];
    amni_postfix_relay_t relays[AMNI_POSTFIX_RELAY_MAX];
    uint32_t next_id;
    uint64_t enqueues;
    uint64_t deliveries;
    uint64_t relay_adds;
    uint64_t rejected_empty_addr;
    uint64_t rejected_relay_denied;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_dup_relay;
}amni_postfix_ctx_t;
void amni_postfix_init(amni_postfix_ctx_t* ctx);
int amni_postfix_allow_relay(amni_postfix_ctx_t* ctx, const char* domain);
uint32_t amni_postfix_enqueue(amni_postfix_ctx_t* ctx, const char* from, const char* to, uint64_t size);
int amni_postfix_deliver(amni_postfix_ctx_t* ctx, uint32_t id);
uint32_t amni_postfix_pending(const amni_postfix_ctx_t* ctx);
#endif
