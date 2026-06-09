#include <string.h>
#include "amni_core/capabilities.h"
void amni_cap_init(amni_cap_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
amni_cap_entry_t* amni_cap_find(amni_cap_ctx_t* ctx, uint32_t pid){
    if(!ctx||pid==0u)return 0;
    for(uint32_t i=0;i<AMNI_CAP_MAX_PIDS;i++)if(ctx->entries[i].in_use&&ctx->entries[i].pid==pid)return &ctx->entries[i];
    return 0;
}
int amni_cap_register(amni_cap_ctx_t* ctx, uint32_t pid, uint64_t bounding){
    if(!ctx||pid==0u)return 0;
    if(amni_cap_find(ctx,pid))return 0;
    for(uint32_t i=0;i<AMNI_CAP_MAX_PIDS;i++){
        if(!ctx->entries[i].in_use){
            ctx->entries[i].in_use=1u;
            ctx->entries[i].pid=pid;
            ctx->entries[i].bounding=bounding&AMNI_CAP_FULL;
            ctx->entries[i].effective=bounding&AMNI_CAP_FULL;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_cap_drop_bounding(amni_cap_ctx_t* ctx, uint32_t pid, uint64_t mask){
    amni_cap_entry_t* e=amni_cap_find(ctx,pid);
    if(!e)return 0;
    e->bounding&=~mask;
    e->effective&=e->bounding;
    ctx->drops++;
    return 1;
}
int amni_cap_set_effective(amni_cap_ctx_t* ctx, uint32_t pid, uint64_t mask){
    amni_cap_entry_t* e=amni_cap_find(ctx,pid);
    if(!e)return 0;
    if((mask&~e->bounding)!=0ull){ctx->rejected_regrant++;return 0;}
    e->effective=mask;
    return 1;
}
int amni_cap_exec_file(amni_cap_ctx_t* ctx, uint32_t pid, uint64_t file_caps){
    amni_cap_entry_t* e=amni_cap_find(ctx,pid);
    if(!e)return 0;
    uint64_t granted=file_caps&e->bounding&AMNI_CAP_FULL;
    e->effective|=granted;
    return 1;
}
int amni_cap_check(amni_cap_ctx_t* ctx, uint32_t pid, uint64_t cap){
    amni_cap_entry_t* e=amni_cap_find(ctx,pid);
    if(!e){if(ctx)ctx->checks_fail++;return 0;}
    int ok=(e->effective&cap)==cap;
    if(ok)ctx->checks_pass++;else ctx->checks_fail++;
    return ok;
}
