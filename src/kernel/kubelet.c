#include <string.h>
#include "amni_core/kubelet.h"
static void amni_kubelet_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_kubelet_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_kubelet_init(amni_kubelet_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static amni_kubelet_pod_t* amni_kubelet_find(amni_kubelet_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_KUBELET_POD_MAX;i++)if(ctx->pods[i].in_use&&amni_kubelet_eq(ctx->pods[i].name,name))return &ctx->pods[i];
    return 0;
}
int amni_kubelet_schedule(amni_kubelet_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_kubelet_find(ctx,name)){ctx->rejected_dup_pod++;return 0;}
    for(uint32_t i=0;i<AMNI_KUBELET_POD_MAX;i++){
        if(!ctx->pods[i].in_use){
            amni_kubelet_pod_t* p=&ctx->pods[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;p->phase=AMNI_KUBELET_PHASE_PENDING;
            amni_kubelet_cpy(p->name,name,AMNI_KUBELET_NAME_MAX);
            ctx->schedules++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_kubelet_transition(amni_kubelet_ctx_t* ctx, const char* name, uint32_t phase){
    if(!ctx||!name)return 0;
    if(phase>AMNI_KUBELET_PHASE_FAILED){ctx->rejected_bad_phase++;return 0;}
    amni_kubelet_pod_t* p=amni_kubelet_find(ctx,name);
    if(!p){ctx->rejected_unknown++;return 0;}
    p->phase=phase;ctx->transitions++;return 1;
}
int amni_kubelet_report(amni_kubelet_ctx_t* ctx, const char* name, uint32_t ready){
    if(!ctx||!name)return 0;
    amni_kubelet_pod_t* p=amni_kubelet_find(ctx,name);
    if(!p){ctx->rejected_unknown++;return 0;}
    p->ready=ready?1u:0u;ctx->reports++;return 1;
}
int amni_kubelet_restart(amni_kubelet_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    amni_kubelet_pod_t* p=amni_kubelet_find(ctx,name);
    if(!p){ctx->rejected_unknown++;return 0;}
    p->restarts++;return 1;
}
