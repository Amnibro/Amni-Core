#include <string.h>
#include "amni_core/oom.h"
static amni_oom_proc_t* find(amni_oom_ctx_t* ctx, uint32_t pid){
    for(uint32_t i=0;i<AMNI_OOM_PROC_MAX;i++)if(ctx->procs[i].in_use&&ctx->procs[i].pid==pid)return &ctx->procs[i];
    return 0;
}
void amni_oom_init(amni_oom_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_oom_track(amni_oom_ctx_t* ctx, uint32_t pid, uint64_t rss_bytes, int32_t nice, int32_t adj, uint32_t is_kernel){
    if(!ctx||pid==0u)return 0;
    if(find(ctx,pid))return 0;
    for(uint32_t i=0;i<AMNI_OOM_PROC_MAX;i++){
        if(!ctx->procs[i].in_use){
            amni_oom_proc_t* p=&ctx->procs[i];
            p->in_use=1u;
            p->pid=pid;
            p->rss_bytes=rss_bytes;
            p->nice=nice;
            p->oom_score_adj=adj<AMNI_OOM_ADJ_NEVER?AMNI_OOM_ADJ_NEVER:(adj>AMNI_OOM_ADJ_MAX?AMNI_OOM_ADJ_MAX:adj);
            p->is_kernel=is_kernel?1u:0u;
            p->created_ms=ctx->now_ms;
            return 1;
        }
    }
    return 0;
}
int amni_oom_update_rss(amni_oom_ctx_t* ctx, uint32_t pid, uint64_t rss_bytes){
    if(!ctx)return 0;
    amni_oom_proc_t* p=find(ctx,pid);
    if(!p)return 0;
    p->rss_bytes=rss_bytes;
    return 1;
}
int amni_oom_untrack(amni_oom_ctx_t* ctx, uint32_t pid){
    if(!ctx)return 0;
    amni_oom_proc_t* p=find(ctx,pid);
    if(!p)return 0;
    memset(p,0,sizeof(*p));
    return 1;
}
int64_t amni_oom_score(const amni_oom_proc_t* p){
    if(!p||!p->in_use)return 0;
    int64_t base=(int64_t)(p->rss_bytes>>10);
    int64_t nice_bias=(int64_t)p->nice*128;
    int64_t adj=(int64_t)p->oom_score_adj*1024;
    return base+nice_bias+adj;
}
uint32_t amni_oom_select_victim(const amni_oom_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t victim=0u;
    int64_t best=-1;
    for(uint32_t i=0;i<AMNI_OOM_PROC_MAX;i++){
        const amni_oom_proc_t* p=&ctx->procs[i];
        if(!p->in_use||p->is_kernel||p->pid==1u||p->oom_score_adj==AMNI_OOM_ADJ_NEVER)continue;
        int64_t s=amni_oom_score(p);
        if(victim==0u||s>best){victim=p->pid;best=s;}
    }
    return victim;
}
uint32_t amni_oom_kill_worst(amni_oom_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t protected_count=0u;
    uint32_t candidates=0u;
    for(uint32_t i=0;i<AMNI_OOM_PROC_MAX;i++){
        const amni_oom_proc_t* p=&ctx->procs[i];
        if(!p->in_use)continue;
        if(p->is_kernel||p->pid==1u||p->oom_score_adj==AMNI_OOM_ADJ_NEVER)protected_count++;
        else candidates++;
    }
    ctx->protects+=protected_count;
    if(candidates==0u){ctx->no_victim++;return 0u;}
    uint32_t v=amni_oom_select_victim(ctx);
    if(v==0u){ctx->no_victim++;return 0u;}
    amni_oom_untrack(ctx,v);
    ctx->kills++;
    return v;
}
void amni_oom_advance(amni_oom_ctx_t* ctx, uint64_t delta_ms){if(ctx)ctx->now_ms+=delta_ms;}
