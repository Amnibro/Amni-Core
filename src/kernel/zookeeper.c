#include <string.h>
#include "amni_core/zookeeper.h"
static void amni_zk_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_zk_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_zk_init(amni_zk_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_session=1u;}}
uint32_t amni_zk_session_open(amni_zk_ctx_t* ctx){
    if(!ctx)return 0u;
    return ctx->next_session++;
}
static amni_zk_node_t* amni_zk_find(amni_zk_ctx_t* ctx, const char* path){
    for(uint32_t i=0;i<AMNI_ZK_NODE_MAX;i++)if(ctx->nodes[i].in_use&&amni_zk_eq(ctx->nodes[i].path,path))return &ctx->nodes[i];
    return 0;
}
int amni_zk_create(amni_zk_ctx_t* ctx, const char* path, uint32_t ephemeral, uint32_t session_id){
    if(!ctx||!path)return 0;
    if(!path[0]){ctx->rejected_empty++;return 0;}
    if(amni_zk_find(ctx,path)){ctx->rejected_dup_path++;return 0;}
    for(uint32_t i=0;i<AMNI_ZK_NODE_MAX;i++){
        if(!ctx->nodes[i].in_use){
            amni_zk_node_t* n=&ctx->nodes[i];
            memset(n,0,sizeof(*n));
            n->in_use=1u;n->ephemeral=ephemeral?1u:0u;n->session_id=session_id;
            amni_zk_cpy(n->path,path,AMNI_ZK_PATH_MAX);
            ctx->creates++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_zk_set(amni_zk_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0;
    amni_zk_node_t* n=amni_zk_find(ctx,path);
    if(!n){ctx->rejected_no_path++;return 0;}
    n->version++;ctx->sets++;return 1;
}
int amni_zk_get(amni_zk_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0;
    amni_zk_node_t* n=amni_zk_find(ctx,path);
    if(!n){ctx->rejected_no_path++;return 0;}
    ctx->gets++;return 1;
}
int amni_zk_delete(amni_zk_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0;
    amni_zk_node_t* n=amni_zk_find(ctx,path);
    if(!n){ctx->rejected_no_path++;return 0;}
    n->in_use=0u;ctx->deletes++;return 1;
}
uint32_t amni_zk_session_close(amni_zk_ctx_t* ctx, uint32_t session_id){
    if(!ctx||session_id==0u)return 0u;
    uint32_t culled=0u;
    for(uint32_t i=0;i<AMNI_ZK_NODE_MAX;i++){
        amni_zk_node_t* n=&ctx->nodes[i];
        if(n->in_use&&n->ephemeral&&n->session_id==session_id){n->in_use=0u;culled++;}
    }
    ctx->session_expires++;
    return culled;
}
