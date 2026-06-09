#include <string.h>
#include "amni_core/rabbitmq.h"
static void amni_rmq_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_rmq_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_rmq_init(amni_rmq_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_msg=1u;}}
static int amni_rmq_find_queue(const amni_rmq_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_RMQ_QUEUE_MAX;i++)if(ctx->queues[i].in_use&&amni_rmq_eq(ctx->queues[i].name,name))return (int)i;
    return -1;
}
int amni_rmq_queue_declare(amni_rmq_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_rmq_find_queue(ctx,name)>=0){ctx->rejected_dup_queue++;return 0;}
    for(uint32_t i=0;i<AMNI_RMQ_QUEUE_MAX;i++){
        if(!ctx->queues[i].in_use){
            amni_rmq_queue_t* q=&ctx->queues[i];
            memset(q,0,sizeof(*q));
            q->in_use=1u;
            amni_rmq_cpy(q->name,name,AMNI_RMQ_NAME_MAX);
            ctx->queue_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_rmq_publish(amni_rmq_ctx_t* ctx, const char* queue){
    if(!ctx||!queue)return 0u;
    int qi=amni_rmq_find_queue(ctx,queue);
    if(qi<0){ctx->rejected_no_queue++;return 0u;}
    for(uint32_t i=0;i<AMNI_RMQ_MSG_MAX;i++){
        if(!ctx->msgs[i].in_use){
            amni_rmq_msg_t* m=&ctx->msgs[i];
            memset(m,0,sizeof(*m));
            m->in_use=1u;m->queue_idx=(uint32_t)qi;m->id=ctx->next_msg++;
            ctx->queues[qi].pending++;ctx->queues[qi].total_published++;
            ctx->publishes++;
            return m->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
uint32_t amni_rmq_consume(amni_rmq_ctx_t* ctx, const char* queue){
    if(!ctx||!queue)return 0u;
    int qi=amni_rmq_find_queue(ctx,queue);
    if(qi<0){ctx->rejected_no_queue++;return 0u;}
    if(ctx->queues[qi].pending==0u){ctx->rejected_empty++;return 0u;}
    for(uint32_t i=0;i<AMNI_RMQ_MSG_MAX;i++){
        amni_rmq_msg_t* m=&ctx->msgs[i];
        if(m->in_use&&m->queue_idx==(uint32_t)qi){
            ctx->queues[qi].pending--;ctx->queues[qi].total_consumed++;
            ctx->consumes++;
            return m->id;
        }
    }
    ctx->rejected_empty++;
    return 0u;
}
int amni_rmq_ack(amni_rmq_ctx_t* ctx, uint32_t msg_id){
    if(!ctx||msg_id==0u)return 0;
    for(uint32_t i=0;i<AMNI_RMQ_MSG_MAX;i++){
        if(ctx->msgs[i].in_use&&ctx->msgs[i].id==msg_id){
            ctx->msgs[i].in_use=0u;ctx->acks++;return 1;
        }
    }
    ctx->rejected_empty++;
    return 0;
}
