#include <string.h>
#include "amni_core/argo.h"
static void amni_argo_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_argo_init(amni_argo_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_argo_find_wf(const amni_argo_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_ARGO_WF_MAX;i++)if(ctx->wfs[i].in_use&&ctx->wfs[i].id==id)return (int)i;
    return -1;
}
static amni_argo_node_t* amni_argo_find_node(amni_argo_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_ARGO_NODE_MAX;i++)if(ctx->nodes[i].in_use&&ctx->nodes[i].id==id)return &ctx->nodes[i];
    return 0;
}
uint32_t amni_argo_workflow(amni_argo_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0u;
    for(uint32_t i=0;i<AMNI_ARGO_WF_MAX;i++){
        if(!ctx->wfs[i].in_use){
            amni_argo_wf_t* w=&ctx->wfs[i];
            memset(w,0,sizeof(*w));
            w->in_use=1u;w->id=ctx->next_id++;
            amni_argo_cpy(w->name,name,AMNI_ARGO_NAME_MAX);
            ctx->wf_creates++;
            return w->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
uint32_t amni_argo_node(amni_argo_ctx_t* ctx, uint32_t wf_id, uint32_t parent_id, const char* name){
    if(!ctx||!name||!name[0])return 0u;
    int wi=amni_argo_find_wf(ctx,wf_id);
    if(wi<0){ctx->rejected_no_wf++;return 0u;}
    if(parent_id!=0u&&!amni_argo_find_node(ctx,parent_id)){ctx->rejected_no_parent++;return 0u;}
    for(uint32_t i=0;i<AMNI_ARGO_NODE_MAX;i++){
        if(!ctx->nodes[i].in_use){
            amni_argo_node_t* n=&ctx->nodes[i];
            memset(n,0,sizeof(*n));
            n->in_use=1u;n->id=ctx->next_id++;n->wf_idx=(uint32_t)wi;n->parent_id=parent_id;
            amni_argo_cpy(n->name,name,AMNI_ARGO_NAME_MAX);
            ctx->wfs[wi].node_count++;
            ctx->node_adds++;
            return n->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_argo_complete(amni_argo_ctx_t* ctx, uint32_t node_id){
    if(!ctx||node_id==0u)return 0;
    amni_argo_node_t* n=amni_argo_find_node(ctx,node_id);
    if(!n){ctx->rejected_unknown_node++;return 0;}
    if(n->finished){ctx->rejected_already_done++;return 0;}
    if(n->parent_id!=0u){
        amni_argo_node_t* p=amni_argo_find_node(ctx,n->parent_id);
        if(!p||!p->finished){ctx->rejected_parent_unfinished++;return 0;}
    }
    n->finished=1u;ctx->completes++;return 1;
}
