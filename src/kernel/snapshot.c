#include <string.h>
#include "amni_core/snapshot.h"
static amni_snapshot_t* snap_find(amni_snapshot_ctx_t* ctx, uint32_t id){
    if(id==0u)return 0;
    for(uint32_t i=0;i<AMNI_SNAPSHOT_MAX;i++)if(ctx->snaps[i].in_use&&ctx->snaps[i].id==id)return &ctx->snaps[i];
    return 0;
}
void amni_snapshot_init(amni_snapshot_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_snapshot_take(amni_snapshot_ctx_t* ctx, const char* name, uint64_t delta_bytes){
    if(!ctx||!name)return 0u;
    for(uint32_t i=0;i<AMNI_SNAPSHOT_MAX;i++){
        if(!ctx->snaps[i].in_use){
            amni_snapshot_t* s=&ctx->snaps[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;
            s->id=ctx->next_id++;
            uint32_t k=0u;
            for(;k<AMNI_SNAPSHOT_NAME_MAX-1u&&name[k];k++)s->name[k]=name[k];
            s->name[k]='\0';
            s->parent_id=ctx->active_id;
            s->created_at_ms=ctx->now_ms;
            s->delta_bytes=delta_bytes;
            ctx->active_id=s->id;
            ctx->taken++;
            return s->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_snapshot_protect(amni_snapshot_ctx_t* ctx, uint32_t id, uint32_t protect){
    amni_snapshot_t* s=snap_find(ctx,id);
    if(!s)return 0;
    s->protected_flag=protect?1u:0u;
    return 1;
}
int amni_snapshot_restore(amni_snapshot_ctx_t* ctx, uint32_t id){
    amni_snapshot_t* s=snap_find(ctx,id);
    if(!s)return 0;
    ctx->active_id=id;
    ctx->restored++;
    return 1;
}
int amni_snapshot_delete(amni_snapshot_ctx_t* ctx, uint32_t id){
    amni_snapshot_t* s=snap_find(ctx,id);
    if(!s)return 0;
    if(s->protected_flag){
        uint32_t other_unprotected=0u;
        for(uint32_t i=0;i<AMNI_SNAPSHOT_MAX;i++){
            if(ctx->snaps[i].in_use&&ctx->snaps[i].id!=id&&!ctx->snaps[i].protected_flag)other_unprotected=1u;
        }
        uint32_t last_protected=1u;
        for(uint32_t i=0;i<AMNI_SNAPSHOT_MAX;i++){
            if(ctx->snaps[i].in_use&&ctx->snaps[i].id!=id&&ctx->snaps[i].protected_flag){last_protected=0u;break;}
        }
        if(last_protected&&!other_unprotected){ctx->rejected_protected++;return 0;}
    }
    for(uint32_t i=0;i<AMNI_SNAPSHOT_MAX;i++){
        if(ctx->snaps[i].in_use&&ctx->snaps[i].parent_id==id)ctx->snaps[i].parent_id=s->parent_id;
    }
    if(ctx->active_id==id)ctx->active_id=s->parent_id;
    memset(s,0,sizeof(*s));
    ctx->deleted_count++;
    return 1;
}
uint32_t amni_snapshot_chain_depth(const amni_snapshot_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0u;
    uint32_t depth=0u;
    uint32_t cur=id;
    for(uint32_t safety=0;safety<AMNI_SNAPSHOT_MAX*2u;safety++){
        const amni_snapshot_t* s=0;
        for(uint32_t i=0;i<AMNI_SNAPSHOT_MAX;i++)if(ctx->snaps[i].in_use&&ctx->snaps[i].id==cur){s=&ctx->snaps[i];break;}
        if(!s)break;
        depth++;
        if(s->parent_id==0u)break;
        cur=s->parent_id;
    }
    return depth;
}
uint32_t amni_snapshot_count(const amni_snapshot_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SNAPSHOT_MAX;i++)if(ctx->snaps[i].in_use)n++;
    return n;
}
