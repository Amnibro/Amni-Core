#include <string.h>
#include "amni_core/docker.h"
static void amni_docker_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_docker_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_docker_init(amni_docker_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_docker_find_img(const amni_docker_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_DOCKER_IMG_MAX;i++)if(ctx->imgs[i].in_use&&amni_docker_eq(ctx->imgs[i].name,name))return (int)i;
    return -1;
}
int amni_docker_pull(amni_docker_ctx_t* ctx, const char* image, uint64_t size_bytes){
    if(!ctx||!image||!image[0])return 0;
    if(amni_docker_find_img(ctx,image)>=0){ctx->rejected_dup_img++;return 0;}
    for(uint32_t i=0;i<AMNI_DOCKER_IMG_MAX;i++){
        if(!ctx->imgs[i].in_use){
            ctx->imgs[i].in_use=1u;ctx->imgs[i].size_bytes=size_bytes;
            amni_docker_cpy(ctx->imgs[i].name,image,AMNI_DOCKER_NAME_MAX);
            ctx->pulls++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_docker_run(amni_docker_ctx_t* ctx, const char* image, const char* name){
    if(!ctx||!image||!name||!name[0])return 0u;
    int ii=amni_docker_find_img(ctx,image);
    if(ii<0){ctx->rejected_no_img++;return 0u;}
    for(uint32_t i=0;i<AMNI_DOCKER_CT_MAX;i++)
        if(ctx->cts[i].in_use&&amni_docker_eq(ctx->cts[i].name,name)){ctx->rejected_dup_name++;return 0u;}
    for(uint32_t i=0;i<AMNI_DOCKER_CT_MAX;i++){
        if(!ctx->cts[i].in_use){
            amni_docker_ct_t* c=&ctx->cts[i];
            memset(c,0,sizeof(*c));
            c->in_use=1u;c->id=ctx->next_id++;c->img_idx=(uint32_t)ii;c->running=1u;
            amni_docker_cpy(c->name,name,AMNI_DOCKER_NAME_MAX);
            ctx->runs++;
            return c->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_docker_ct_t* amni_docker_find_ct(amni_docker_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_DOCKER_CT_MAX;i++)if(ctx->cts[i].in_use&&ctx->cts[i].id==id)return &ctx->cts[i];
    return 0;
}
int amni_docker_stop(amni_docker_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_docker_ct_t* c=amni_docker_find_ct(ctx,id);
    if(!c){ctx->rejected_unknown++;return 0;}
    if(!c->running){ctx->rejected_not_running++;return 0;}
    c->running=0u;ctx->stops++;return 1;
}
int amni_docker_rm(amni_docker_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_docker_ct_t* c=amni_docker_find_ct(ctx,id);
    if(!c){ctx->rejected_unknown++;return 0;}
    c->in_use=0u;ctx->removes++;return 1;
}
