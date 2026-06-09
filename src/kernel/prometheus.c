#include <string.h>
#include "amni_core/prometheus.h"
static void amni_prom_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_prom_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_prom_init(amni_prom_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static int amni_prom_find_target(const amni_prom_ctx_t* ctx, const char* ep){
    for(uint32_t i=0;i<AMNI_PROM_TARGET_MAX;i++)if(ctx->targets[i].in_use&&amni_prom_eq(ctx->targets[i].endpoint,ep))return (int)i;
    return -1;
}
int amni_prom_add_target(amni_prom_ctx_t* ctx, const char* endpoint){
    if(!ctx||!endpoint||!endpoint[0])return 0;
    if(amni_prom_find_target(ctx,endpoint)>=0){ctx->rejected_dup_target++;return 0;}
    for(uint32_t i=0;i<AMNI_PROM_TARGET_MAX;i++){
        if(!ctx->targets[i].in_use){
            amni_prom_target_t* t=&ctx->targets[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;t->up=1u;
            amni_prom_cpy(t->endpoint,endpoint,AMNI_PROM_NAME_MAX);
            ctx->target_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_prom_set_up(amni_prom_ctx_t* ctx, const char* endpoint, uint32_t up){
    if(!ctx||!endpoint)return 0;
    int ti=amni_prom_find_target(ctx,endpoint);
    if(ti<0){ctx->rejected_no_target++;return 0;}
    ctx->targets[ti].up=up?1u:0u;return 1;
}
static amni_prom_series_t* amni_prom_find_series(amni_prom_ctx_t* ctx, uint32_t ti, const char* metric){
    for(uint32_t i=0;i<AMNI_PROM_SERIES_MAX;i++)if(ctx->series[i].in_use&&ctx->series[i].target_idx==ti&&amni_prom_eq(ctx->series[i].metric,metric))return &ctx->series[i];
    return 0;
}
int amni_prom_scrape(amni_prom_ctx_t* ctx, const char* endpoint, const char* metric, double value){
    if(!ctx||!endpoint||!metric)return 0;
    if(!metric[0]){ctx->rejected_empty_metric++;return 0;}
    int ti=amni_prom_find_target(ctx,endpoint);
    if(ti<0){ctx->rejected_no_target++;return 0;}
    if(!ctx->targets[ti].up){ctx->rejected_target_down++;return 0;}
    ctx->targets[ti].scrapes++;ctx->scrapes_total++;
    amni_prom_series_t* s=amni_prom_find_series(ctx,(uint32_t)ti,metric);
    if(s){s->value=value;s->samples++;ctx->series_writes++;return 1;}
    for(uint32_t i=0;i<AMNI_PROM_SERIES_MAX;i++){
        if(!ctx->series[i].in_use){
            amni_prom_series_t* n=&ctx->series[i];
            memset(n,0,sizeof(*n));
            n->in_use=1u;n->target_idx=(uint32_t)ti;n->value=value;n->samples=1ull;
            amni_prom_cpy(n->metric,metric,AMNI_PROM_NAME_MAX);
            ctx->series_writes++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_prom_query(amni_prom_ctx_t* ctx, const char* endpoint, const char* metric, double* out){
    if(!ctx||!endpoint||!metric||!out)return 0;
    int ti=amni_prom_find_target(ctx,endpoint);
    if(ti<0){ctx->rejected_no_target++;return 0;}
    amni_prom_series_t* s=amni_prom_find_series(ctx,(uint32_t)ti,metric);
    if(!s)return 0;
    *out=s->value;return 1;
}
