#include <string.h>
#include "amni_core/dotnet_rt.h"
static void amni_dnrt_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_dnrt_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_dnrt_init(amni_dnrt_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_dnrt_find_asm(const amni_dnrt_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_DNRT_ASM_MAX;i++)if(ctx->asms[i].in_use&&amni_dnrt_eq(ctx->asms[i].name,name))return (int)i;
    return -1;
}
int amni_dnrt_load_asm(amni_dnrt_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_dnrt_find_asm(ctx,name)>=0){ctx->rejected_dup_asm++;return 0;}
    for(uint32_t i=0;i<AMNI_DNRT_ASM_MAX;i++){
        if(!ctx->asms[i].in_use){
            ctx->asms[i].in_use=1u;
            amni_dnrt_cpy(ctx->asms[i].name,name,AMNI_DNRT_NAME_MAX);
            ctx->asm_loads++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_dnrt_create_domain(amni_dnrt_ctx_t* ctx, const char* asm_name){
    if(!ctx||!asm_name)return 0u;
    int ai=amni_dnrt_find_asm(ctx,asm_name);
    if(ai<0){ctx->rejected_no_asm++;return 0u;}
    for(uint32_t i=0;i<AMNI_DNRT_DOMAIN_MAX;i++){
        if(!ctx->domains[i].in_use){
            amni_dnrt_domain_t* d=&ctx->domains[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;d->id=ctx->next_id++;d->asm_idx=(uint32_t)ai;
            ctx->domain_creates++;
            return d->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_dnrt_domain_t* amni_dnrt_find_domain(amni_dnrt_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_DNRT_DOMAIN_MAX;i++)if(ctx->domains[i].in_use&&ctx->domains[i].id==id)return &ctx->domains[i];
    return 0;
}
int amni_dnrt_invoke(amni_dnrt_ctx_t* ctx, uint32_t domain_id){
    if(!ctx||domain_id==0u)return 0;
    amni_dnrt_domain_t* d=amni_dnrt_find_domain(ctx,domain_id);
    if(!d){ctx->rejected_unknown++;return 0;}
    d->invokes++;ctx->invokes++;return 1;
}
int amni_dnrt_unload_domain(amni_dnrt_ctx_t* ctx, uint32_t domain_id){
    if(!ctx||domain_id==0u)return 0;
    amni_dnrt_domain_t* d=amni_dnrt_find_domain(ctx,domain_id);
    if(!d){ctx->rejected_unknown++;return 0;}
    d->in_use=0u;ctx->domain_unloads++;return 1;
}
