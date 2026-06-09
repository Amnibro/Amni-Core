#include <string.h>
#include "amni_core/cgroups.h"
void amni_cg_init(amni_cg_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_cg_t* amni_cg_find(amni_cg_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_CG_MAX;i++)if(ctx->cg[i].in_use&&ctx->cg[i].id==id)return &ctx->cg[i];
    return 0;
}
uint32_t amni_cg_create(amni_cg_ctx_t* ctx, uint32_t parent_id, const char* name){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_CG_MAX;i++){
        if(!ctx->cg[i].in_use){
            amni_cg_t* c=&ctx->cg[i];
            memset(c,0,sizeof(*c));
            c->in_use=1u;
            c->id=ctx->next_id++;
            c->parent_id=parent_id;
            if(name){uint32_t n=0;while(n<AMNI_CG_NAME_MAX-1u&&name[n]){c->name[n]=name[n];n++;}c->name[n]=0;}
            c->mem_max=0xFFFFFFFFFFFFFFFFull;
            c->mem_high=0xFFFFFFFFFFFFFFFFull;
            c->cpu_weight=100u;
            c->io_weight=100u;
            ctx->creates++;
            return c->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_cg_set_mem(amni_cg_ctx_t* ctx, uint32_t id, uint64_t mn, uint64_t lo, uint64_t hi, uint64_t mx){
    amni_cg_t* c=amni_cg_find(ctx,id);
    if(!c)return 0;
    if(!(mx>=hi&&hi>=lo&&lo>=mn)){ctx->rejected_bad_mem_order++;return 0;}
    c->mem_min=mn;c->mem_low=lo;c->mem_high=hi;c->mem_max=mx;
    return 1;
}
int amni_cg_set_cpu_weight(amni_cg_ctx_t* ctx, uint32_t id, uint32_t w){
    amni_cg_t* c=amni_cg_find(ctx,id);
    if(!c)return 0;
    if(w<1u||w>10000u){ctx->rejected_bad_cpu_weight++;return 0;}
    c->cpu_weight=w;
    return 1;
}
int amni_cg_set_io_weight(amni_cg_ctx_t* ctx, uint32_t id, uint32_t w){
    amni_cg_t* c=amni_cg_find(ctx,id);
    if(!c)return 0;
    if(w<1u||w>10000u)return 0;
    c->io_weight=w;
    return 1;
}
int amni_cg_attach(amni_cg_ctx_t* ctx, uint32_t id, uint32_t pid){
    amni_cg_t* c=amni_cg_find(ctx,id);
    if(!c||pid==0u)return 0;
    if(c->pid_count>=AMNI_CG_PIDS_MAX)return 0;
    for(uint32_t i=0;i<c->pid_count;i++)if(c->pids[i]==pid)return 1;
    c->pids[c->pid_count++]=pid;
    return 1;
}
int amni_cg_detach(amni_cg_ctx_t* ctx, uint32_t id, uint32_t pid){
    amni_cg_t* c=amni_cg_find(ctx,id);
    if(!c)return 0;
    for(uint32_t i=0;i<c->pid_count;i++){
        if(c->pids[i]==pid){
            c->pids[i]=c->pids[c->pid_count-1u];
            c->pid_count--;
            return 1;
        }
    }
    return 0;
}
int amni_cg_charge(amni_cg_ctx_t* ctx, uint32_t id, uint64_t bytes){
    amni_cg_t* c=amni_cg_find(ctx,id);
    if(!c)return 0;
    if(c->mem_used+bytes>c->mem_max){ctx->rejected_oom++;return 0;}
    c->mem_used+=bytes;
    return 1;
}
int amni_cg_uncharge(amni_cg_ctx_t* ctx, uint32_t id, uint64_t bytes){
    amni_cg_t* c=amni_cg_find(ctx,id);
    if(!c)return 0;
    if(bytes>c->mem_used)c->mem_used=0ull;else c->mem_used-=bytes;
    return 1;
}
uint32_t amni_cg_count(const amni_cg_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_CG_MAX;i++)if(ctx->cg[i].in_use)n++;
    return n;
}
