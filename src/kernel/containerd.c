#include <string.h>
#include "amni_core/containerd.h"
static void amni_ctrd_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_ctrd_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_ctrd_init(amni_ctrd_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
uint32_t amni_ctrd_create(amni_ctrd_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0u;
    for(uint32_t i=0;i<AMNI_CTRD_TASK_MAX;i++)
        if(ctx->tasks[i].in_use&&amni_ctrd_eq(ctx->tasks[i].name,name)){ctx->rejected_dup_name++;return 0u;}
    for(uint32_t i=0;i<AMNI_CTRD_TASK_MAX;i++){
        if(!ctx->tasks[i].in_use){
            amni_ctrd_task_t* t=&ctx->tasks[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;t->id=ctx->next_id++;t->phase=AMNI_CTRD_PHASE_CREATED;
            amni_ctrd_cpy(t->name,name,AMNI_CTRD_NAME_MAX);
            ctx->creates++;
            return t->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_ctrd_task_t* amni_ctrd_find(amni_ctrd_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_CTRD_TASK_MAX;i++)if(ctx->tasks[i].in_use&&ctx->tasks[i].id==id)return &ctx->tasks[i];
    return 0;
}
int amni_ctrd_start(amni_ctrd_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_ctrd_task_t* t=amni_ctrd_find(ctx,id);
    if(!t){ctx->rejected_unknown++;return 0;}
    if(t->phase==AMNI_CTRD_PHASE_RUNNING){ctx->rejected_already_running++;return 0;}
    t->phase=AMNI_CTRD_PHASE_RUNNING;ctx->starts++;return 1;
}
int amni_ctrd_kill(amni_ctrd_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_ctrd_task_t* t=amni_ctrd_find(ctx,id);
    if(!t){ctx->rejected_unknown++;return 0;}
    if(t->phase!=AMNI_CTRD_PHASE_RUNNING){ctx->rejected_not_running++;return 0;}
    t->phase=AMNI_CTRD_PHASE_STOPPED;ctx->kills++;return 1;
}
int amni_ctrd_delete(amni_ctrd_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_ctrd_task_t* t=amni_ctrd_find(ctx,id);
    if(!t){ctx->rejected_unknown++;return 0;}
    t->in_use=0u;ctx->removes++;return 1;
}
