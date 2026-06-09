#include <string.h>
#include "amni_core/chrony.h"
static void amni_chrony_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_chrony_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_chrony_init(amni_chrony_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_chrony_add(amni_chrony_ctx_t* ctx, const char* addr){
    if(!ctx||!addr||!addr[0])return 0;
    for(uint32_t i=0;i<AMNI_CHRONY_MAX;i++)
        if(ctx->sources[i].in_use&&amni_chrony_eq(ctx->sources[i].addr,addr)){ctx->rejected_dup_source++;return 0;}
    for(uint32_t i=0;i<AMNI_CHRONY_MAX;i++){
        if(!ctx->sources[i].in_use){
            amni_chrony_src_t* s=&ctx->sources[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;
            amni_chrony_cpy(s->addr,addr,AMNI_CHRONY_ADDR_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_chrony_update(amni_chrony_ctx_t* ctx, const char* addr, uint32_t stratum, int64_t offset_ns, uint32_t reachable){
    if(!ctx||!addr)return 0;
    if(stratum>16u){ctx->rejected_bad_stratum++;return 0;}
    for(uint32_t i=0;i<AMNI_CHRONY_MAX;i++){
        amni_chrony_src_t* s=&ctx->sources[i];
        if(!s->in_use||!amni_chrony_eq(s->addr,addr))continue;
        s->stratum=stratum;s->offset_ns=offset_ns;s->reachable=reachable?1u:0u;
        ctx->updates++;
        return 1;
    }
    ctx->rejected_unknown++;
    return 0;
}
int amni_chrony_select_best(amni_chrony_ctx_t* ctx){
    if(!ctx)return 0;
    int32_t best=-1;uint32_t bstr=17u;
    for(uint32_t i=0;i<AMNI_CHRONY_MAX;i++){
        amni_chrony_src_t* s=&ctx->sources[i];
        if(!s->in_use||!s->reachable)continue;
        if(s->stratum<bstr){bstr=s->stratum;best=(int32_t)i;}
    }
    for(uint32_t i=0;i<AMNI_CHRONY_MAX;i++)ctx->sources[i].selected=0u;
    if(best<0)return 0;
    ctx->sources[best].selected=1u;
    ctx->last_offset_ns=ctx->sources[best].offset_ns;
    ctx->selects++;
    return 1;
}
uint32_t amni_chrony_count(const amni_chrony_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_CHRONY_MAX;i++)if(ctx->sources[i].in_use)n++;
    return n;
}
