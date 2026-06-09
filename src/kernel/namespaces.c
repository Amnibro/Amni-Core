#include <string.h>
#include "amni_core/namespaces.h"
void amni_ns_init(amni_ns_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_ns_t* amni_ns_find(amni_ns_ctx_t* ctx, uint32_t type, uint32_t id){
    if(!ctx||type>=AMNI_NS_TYPES||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_NS_PER_TYPE_MAX;i++)if(ctx->nsset[type][i].in_use&&ctx->nsset[type][i].id==id)return &ctx->nsset[type][i];
    return 0;
}
uint32_t amni_ns_unshare(amni_ns_ctx_t* ctx, uint32_t type, uint32_t parent_id, uint32_t init_pid){
    if(!ctx)return 0u;
    if(type>=AMNI_NS_TYPES){ctx->rejected_bad_type++;return 0u;}
    for(uint32_t i=0;i<AMNI_NS_PER_TYPE_MAX;i++){
        if(!ctx->nsset[type][i].in_use){
            amni_ns_t* n=&ctx->nsset[type][i];
            memset(n,0,sizeof(*n));
            n->in_use=1u;
            n->id=ctx->next_id++;
            n->type=type;
            n->parent_id=parent_id;
            n->init_pid=init_pid;
            if(init_pid!=0u){n->members[0]=init_pid;n->member_count=1u;}
            ctx->unshares++;
            return n->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_ns_join(amni_ns_ctx_t* ctx, uint32_t type, uint32_t ns_id, uint32_t pid){
    amni_ns_t* n=amni_ns_find(ctx,type,ns_id);
    if(!n||pid==0u)return 0;
    if(n->member_count>=AMNI_NS_MEMBERS_MAX)return 0;
    for(uint32_t i=0;i<n->member_count;i++)if(n->members[i]==pid)return 1;
    n->members[n->member_count++]=pid;
    return 1;
}
int amni_ns_leave(amni_ns_ctx_t* ctx, uint32_t type, uint32_t ns_id, uint32_t pid){
    amni_ns_t* n=amni_ns_find(ctx,type,ns_id);
    if(!n)return 0;
    for(uint32_t i=0;i<n->member_count;i++){
        if(n->members[i]==pid){
            n->members[i]=n->members[n->member_count-1u];
            n->member_count--;
            return 1;
        }
    }
    return 0;
}
int amni_ns_can_kill(const amni_ns_ctx_t* ctx, uint32_t ns_id, uint32_t killer_pid, uint32_t target_pid){
    if(!ctx)return 0;
    const amni_ns_t* n=0;
    for(uint32_t i=0;i<AMNI_NS_PER_TYPE_MAX;i++)if(ctx->nsset[AMNI_NS_TYPE_PID][i].in_use&&ctx->nsset[AMNI_NS_TYPE_PID][i].id==ns_id){n=&ctx->nsset[AMNI_NS_TYPE_PID][i];break;}
    if(!n)return 1;
    if(target_pid==n->init_pid){
        int killer_is_sibling=0;
        for(uint32_t i=0;i<n->member_count;i++)if(n->members[i]==killer_pid&&killer_pid!=n->init_pid){killer_is_sibling=1;break;}
        if(killer_is_sibling)return 0;
    }
    return 1;
}
uint32_t amni_ns_count(const amni_ns_ctx_t* ctx, uint32_t type){
    if(!ctx||type>=AMNI_NS_TYPES)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_NS_PER_TYPE_MAX;i++)if(ctx->nsset[type][i].in_use)n++;
    return n;
}
