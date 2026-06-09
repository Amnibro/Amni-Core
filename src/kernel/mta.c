#include <string.h>
#include "amni_core/mta.h"
static void amni_mta_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_mta_init(amni_mta_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_mta_enqueue(amni_mta_ctx_t* ctx, const char* from, const char* to, const char* subject){
    if(!ctx||!from||!from[0]||!to||!to[0]||!subject){if(ctx)ctx->rejected_empty++;return 0u;}
    for(uint32_t i=0;i<AMNI_MTA_MAX;i++){
        if(!ctx->msgs[i].in_use){
            amni_mta_msg_t* m=&ctx->msgs[i];
            memset(m,0,sizeof(*m));
            m->in_use=1u;
            m->id=ctx->next_id++;
            amni_mta_strcpy(m->from,from,AMNI_MTA_ADDR_MAX);
            amni_mta_strcpy(m->to,to,AMNI_MTA_ADDR_MAX);
            amni_mta_strcpy(m->subject,subject,AMNI_MTA_SUBJECT_MAX);
            m->state=AMNI_MTA_QUEUED;
            ctx->enqueues++;
            return m->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_mta_send_next(amni_mta_ctx_t* ctx, int succeed){
    if(!ctx)return 0;
    for(uint32_t i=0;i<AMNI_MTA_MAX;i++){
        amni_mta_msg_t* m=&ctx->msgs[i];
        if(!m->in_use||m->state!=AMNI_MTA_QUEUED)continue;
        m->attempts++;
        if(succeed){m->state=AMNI_MTA_SENT;ctx->sends++;return 1;}
        ctx->retries++;
        if(m->attempts>=AMNI_MTA_RETRY_MAX){m->state=AMNI_MTA_DEAD;ctx->dead_letters++;}
        return 0;
    }
    return 0;
}
amni_mta_msg_t* amni_mta_find(amni_mta_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_MTA_MAX;i++)if(ctx->msgs[i].in_use&&ctx->msgs[i].id==id)return &ctx->msgs[i];
    return 0;
}
uint32_t amni_mta_queued_count(const amni_mta_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_MTA_MAX;i++)if(ctx->msgs[i].in_use&&ctx->msgs[i].state==AMNI_MTA_QUEUED)n++;
    return n;
}
