#include <string.h>
#include "amni_core/logrotate.h"
static int amni_logrotate_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_logrotate_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_logrotate_init(amni_logrotate_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_logrotate_rule_t* amni_logrotate_find(amni_logrotate_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0;
    for(uint32_t i=0;i<AMNI_LOGROTATE_MAX;i++)if(ctx->rules[i].in_use&&amni_logrotate_streq(ctx->rules[i].path,path))return &ctx->rules[i];
    return 0;
}
int amni_logrotate_add(amni_logrotate_ctx_t* ctx, const char* path, uint32_t max_keep, uint32_t min_size){
    if(!ctx||!path||!path[0])return 0;
    if(max_keep==0u){ctx->rejected_bad_max_keep++;return 0;}
    if(amni_logrotate_find(ctx,path)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_LOGROTATE_MAX;i++){
        if(!ctx->rules[i].in_use){
            amni_logrotate_rule_t* r=&ctx->rules[i];
            memset(r,0,sizeof(*r));
            r->in_use=1u;
            r->max_keep=max_keep;
            r->min_size=min_size;
            amni_logrotate_strcpy(r->path,path,AMNI_LOGROTATE_PATH_MAX);
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_logrotate_remove(amni_logrotate_ctx_t* ctx, const char* path){
    amni_logrotate_rule_t* r=amni_logrotate_find(ctx,path);
    if(!r){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(r,0,sizeof(*r));
    return 1;
}
int amni_logrotate_rotate(amni_logrotate_ctx_t* ctx, const char* path, uint32_t cur_size){
    amni_logrotate_rule_t* r=amni_logrotate_find(ctx,path);
    if(!r){if(ctx)ctx->rejected_unknown++;return 0;}
    if(cur_size<r->min_size){ctx->rejected_below_min++;return 0;}
    if(r->generations<r->max_keep){
        r->generations++;
    }else{
        ctx->drops++;
    }
    ctx->rotations++;
    return 1;
}
uint32_t amni_logrotate_generations(const amni_logrotate_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0u;
    for(uint32_t i=0;i<AMNI_LOGROTATE_MAX;i++)if(ctx->rules[i].in_use&&amni_logrotate_streq(ctx->rules[i].path,path))return ctx->rules[i].generations;
    return 0u;
}
uint32_t amni_logrotate_count(const amni_logrotate_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_LOGROTATE_MAX;i++)if(ctx->rules[i].in_use)n++;
    return n;
}
