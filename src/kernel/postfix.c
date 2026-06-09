#include <string.h>
#include "amni_core/postfix.h"
static void amni_postfix_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_postfix_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
static const char* amni_postfix_domain(const char* addr){
    uint32_t i=0;while(addr[i]&&addr[i]!='@')i++;return addr[i]=='@'?&addr[i+1u]:0;
}
void amni_postfix_init(amni_postfix_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
int amni_postfix_allow_relay(amni_postfix_ctx_t* ctx, const char* domain){
    if(!ctx||!domain||!domain[0])return 0;
    for(uint32_t i=0;i<AMNI_POSTFIX_RELAY_MAX;i++)
        if(ctx->relays[i].in_use&&amni_postfix_eq(ctx->relays[i].domain,domain)){ctx->rejected_dup_relay++;return 0;}
    for(uint32_t i=0;i<AMNI_POSTFIX_RELAY_MAX;i++){
        if(!ctx->relays[i].in_use){
            ctx->relays[i].in_use=1u;
            amni_postfix_cpy(ctx->relays[i].domain,domain,AMNI_POSTFIX_ADDR_MAX);
            ctx->relay_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
static int amni_postfix_relay_ok(const amni_postfix_ctx_t* ctx, const char* domain){
    if(!domain)return 0;
    for(uint32_t i=0;i<AMNI_POSTFIX_RELAY_MAX;i++)
        if(ctx->relays[i].in_use&&amni_postfix_eq(ctx->relays[i].domain,domain))return 1;
    return 0;
}
uint32_t amni_postfix_enqueue(amni_postfix_ctx_t* ctx, const char* from, const char* to, uint64_t size){
    if(!ctx||!from||!to)return 0u;
    if(!from[0]||!to[0]){ctx->rejected_empty_addr++;return 0u;}
    const char* tod=amni_postfix_domain(to);
    if(!amni_postfix_relay_ok(ctx,tod)){ctx->rejected_relay_denied++;return 0u;}
    for(uint32_t i=0;i<AMNI_POSTFIX_QUEUE_MAX;i++){
        if(!ctx->queue[i].in_use){
            amni_postfix_msg_t* m=&ctx->queue[i];
            memset(m,0,sizeof(*m));
            m->in_use=1u;m->id=ctx->next_id++;m->size=size;
            amni_postfix_cpy(m->from,from,AMNI_POSTFIX_ADDR_MAX);
            amni_postfix_cpy(m->to,to,AMNI_POSTFIX_ADDR_MAX);
            ctx->enqueues++;
            return m->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_postfix_deliver(amni_postfix_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    for(uint32_t i=0;i<AMNI_POSTFIX_QUEUE_MAX;i++){
        if(ctx->queue[i].in_use&&ctx->queue[i].id==id){
            ctx->queue[i].delivered=1u;ctx->queue[i].in_use=0u;ctx->deliveries++;return 1;
        }
    }
    ctx->rejected_unknown++;
    return 0;
}
uint32_t amni_postfix_pending(const amni_postfix_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_POSTFIX_QUEUE_MAX;i++)if(ctx->queue[i].in_use)n++;
    return n;
}
