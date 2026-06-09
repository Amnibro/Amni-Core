#ifndef AMNI_CORE_RABBITMQ_H
#define AMNI_CORE_RABBITMQ_H
#include <stdint.h>
#define AMNI_RMQ_QUEUE_MAX 8
#define AMNI_RMQ_MSG_MAX 32
#define AMNI_RMQ_NAME_MAX 24
typedef struct{
    uint32_t in_use;
    char name[AMNI_RMQ_NAME_MAX];
    uint32_t pending;
    uint64_t total_published;
    uint64_t total_consumed;
}amni_rmq_queue_t;
typedef struct{
    uint32_t in_use;
    uint32_t queue_idx;
    uint32_t id;
}amni_rmq_msg_t;
typedef struct{
    amni_rmq_queue_t queues[AMNI_RMQ_QUEUE_MAX];
    amni_rmq_msg_t msgs[AMNI_RMQ_MSG_MAX];
    uint32_t next_msg;
    uint64_t queue_adds;
    uint64_t publishes;
    uint64_t consumes;
    uint64_t acks;
    uint64_t rejected_dup_queue;
    uint64_t rejected_no_queue;
    uint64_t rejected_full;
    uint64_t rejected_empty;
}amni_rmq_ctx_t;
void amni_rmq_init(amni_rmq_ctx_t* ctx);
int amni_rmq_queue_declare(amni_rmq_ctx_t* ctx, const char* name);
uint32_t amni_rmq_publish(amni_rmq_ctx_t* ctx, const char* queue);
uint32_t amni_rmq_consume(amni_rmq_ctx_t* ctx, const char* queue);
int amni_rmq_ack(amni_rmq_ctx_t* ctx, uint32_t msg_id);
#endif
