#include <string.h>
#include "amni_core/sms.h"
static void amni_sms_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static uint32_t amni_sms_strlen(const char* s){uint32_t n=0;while(s[n])n++;return n;}
void amni_sms_init(amni_sms_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_sms_enqueue(amni_sms_ctx_t* ctx, const char* to, const char* body){
    if(!ctx||!to||!body)return 0u;
    if(!to[0]||to[0]!='+'){ctx->rejected_bad_addr++;return 0u;}
    uint32_t bl=amni_sms_strlen(body);
    if(bl==0u){ctx->rejected_empty_body++;return 0u;}
    if(bl>=AMNI_SMS_BODY_MAX){ctx->rejected_body_too_long++;return 0u;}
    for(uint32_t i=0;i<AMNI_SMS_MAX;i++){
        if(!ctx->msgs[i].in_use){
            amni_sms_msg_t* m=&ctx->msgs[i];
            memset(m,0,sizeof(*m));
            m->in_use=1u;m->id=ctx->next_id++;m->state=AMNI_SMS_STATE_PENDING;
            amni_sms_strcpy(m->to,to,AMNI_SMS_ADDR_MAX);
            amni_sms_strcpy(m->body,body,AMNI_SMS_BODY_MAX);
            ctx->enqueues++;
            return m->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_sms_msg_t* amni_sms_find(amni_sms_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_SMS_MAX;i++)if(ctx->msgs[i].in_use&&ctx->msgs[i].id==id)return &ctx->msgs[i];
    return 0;
}
int amni_sms_mark_sent(amni_sms_ctx_t* ctx, uint32_t id){
    amni_sms_msg_t* m=amni_sms_find(ctx,id);
    if(!m){if(ctx)ctx->rejected_unknown++;return 0;}
    m->state=AMNI_SMS_STATE_SENT;ctx->sends++;return 1;
}
int amni_sms_mark_failed(amni_sms_ctx_t* ctx, uint32_t id){
    amni_sms_msg_t* m=amni_sms_find(ctx,id);
    if(!m){if(ctx)ctx->rejected_unknown++;return 0;}
    m->state=AMNI_SMS_STATE_FAILED;ctx->fails++;return 1;
}
uint32_t amni_sms_pending_count(const amni_sms_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SMS_MAX;i++)if(ctx->msgs[i].in_use&&ctx->msgs[i].state==AMNI_SMS_STATE_PENDING)n++;
    return n;
}
uint32_t amni_sms_count(const amni_sms_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SMS_MAX;i++)if(ctx->msgs[i].in_use)n++;
    return n;
}
