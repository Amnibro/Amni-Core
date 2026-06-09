#include <string.h>
#include "amni_core/resolved.h"
static int amni_resolved_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_resolved_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_resolved_init(amni_resolved_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
int amni_resolved_insert(amni_resolved_ctx_t* ctx, const char* name, uint32_t ipv4, uint32_t ttl){
    if(!ctx||!name||!name[0]){if(ctx)ctx->rejected_bad_name++;return 0;}
    if(ttl==0u){ctx->rejected_bad_ttl++;return 0;}
    for(uint32_t i=0;i<AMNI_RESOLVED_MAX;i++){
        if(ctx->entries[i].in_use&&amni_resolved_streq(ctx->entries[i].name,name)){
            ctx->entries[i].ipv4=ipv4;
            ctx->entries[i].ttl_remaining=ttl;
            ctx->entries[i].age=ctx->tick;
            ctx->inserts++;
            return 1;
        }
    }
    for(uint32_t i=0;i<AMNI_RESOLVED_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_resolved_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            e->ipv4=ipv4;
            e->ttl_remaining=ttl;
            e->age=ctx->tick;
            amni_resolved_strcpy(e->name,name,AMNI_RESOLVED_NAME_MAX);
            ctx->inserts++;
            return 1;
        }
    }
    uint32_t oldest=0u;uint64_t oa=ctx->entries[0].age;
    for(uint32_t i=1;i<AMNI_RESOLVED_MAX;i++)if(ctx->entries[i].age<oa){oa=ctx->entries[i].age;oldest=i;}
    amni_resolved_entry_t* e=&ctx->entries[oldest];
    memset(e,0,sizeof(*e));
    e->in_use=1u;
    e->ipv4=ipv4;
    e->ttl_remaining=ttl;
    e->age=ctx->tick;
    amni_resolved_strcpy(e->name,name,AMNI_RESOLVED_NAME_MAX);
    ctx->evictions++;
    ctx->inserts++;
    return 1;
}
uint32_t amni_resolved_query(amni_resolved_ctx_t* ctx, const char* name){
    if(!ctx||!name){if(ctx)ctx->misses++;return 0u;}
    for(uint32_t i=0;i<AMNI_RESOLVED_MAX;i++){
        if(ctx->entries[i].in_use&&ctx->entries[i].ttl_remaining>0u&&amni_resolved_streq(ctx->entries[i].name,name)){
            ctx->hits++;
            return ctx->entries[i].ipv4;
        }
    }
    ctx->misses++;
    return 0u;
}
void amni_resolved_tick(amni_resolved_ctx_t* ctx, uint32_t secs){
    if(!ctx)return;
    ctx->tick+=secs;
    for(uint32_t i=0;i<AMNI_RESOLVED_MAX;i++){
        if(ctx->entries[i].in_use){
            if(ctx->entries[i].ttl_remaining<=secs){
                ctx->entries[i].ttl_remaining=0u;
                memset(&ctx->entries[i],0,sizeof(ctx->entries[i]));
                ctx->expiries++;
            }else{
                ctx->entries[i].ttl_remaining-=secs;
            }
        }
    }
}
uint32_t amni_resolved_count(const amni_resolved_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_RESOLVED_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
