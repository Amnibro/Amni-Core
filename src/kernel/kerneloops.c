#include <string.h>
#include "amni_core/kerneloops.h"
static void amni_koops_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_koops_init(amni_koops_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_koops_submit(amni_koops_ctx_t* ctx, uint64_t ts, const char* subsys, const char* msg, uint32_t severity){
    if(!ctx||!subsys||!msg)return 0;
    if(!msg[0]){ctx->rejected_empty_msg++;return 0;}
    for(uint32_t i=0;i<AMNI_KOOPS_MAX;i++){
        if(!ctx->recs[i].in_use){
            amni_koops_rec_t* r=&ctx->recs[i];
            memset(r,0,sizeof(*r));
            r->in_use=1u;r->ts=ts;r->severity=severity;
            amni_koops_cpy(r->subsys,subsys,AMNI_KOOPS_SUBSYS_MAX);
            amni_koops_cpy(r->msg,msg,AMNI_KOOPS_MSG_MAX);
            ctx->submits++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_koops_clear(amni_koops_ctx_t* ctx){
    if(!ctx)return 0;
    for(uint32_t i=0;i<AMNI_KOOPS_MAX;i++)ctx->recs[i].in_use=0u;
    ctx->clears++;return 1;
}
uint32_t amni_koops_count(const amni_koops_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_KOOPS_MAX;i++)if(ctx->recs[i].in_use)n++;
    return n;
}
