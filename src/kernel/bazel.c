#include <string.h>
#include "amni_core/bazel.h"
static void amni_bazel_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_bazel_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_bazel_init(amni_bazel_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_bazel_find_ws(const amni_bazel_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_BAZEL_WS_MAX;i++)if(ctx->workspaces[i].in_use&&amni_bazel_eq(ctx->workspaces[i].name,name))return (int)i;
    return -1;
}
static int amni_bazel_find_rule(const amni_bazel_ctx_t* ctx, uint32_t ws_idx, const char* label){
    for(uint32_t i=0;i<AMNI_BAZEL_RULE_MAX;i++)if(ctx->rules[i].in_use&&ctx->rules[i].ws_idx==ws_idx&&amni_bazel_eq(ctx->rules[i].label,label))return (int)i;
    return -1;
}
int amni_bazel_add_ws(amni_bazel_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_bazel_find_ws(ctx,name)>=0){ctx->rejected_dup_ws++;return 0;}
    for(uint32_t i=0;i<AMNI_BAZEL_WS_MAX;i++){
        if(!ctx->workspaces[i].in_use){
            ctx->workspaces[i].in_use=1u;
            amni_bazel_cpy(ctx->workspaces[i].name,name,AMNI_BAZEL_NAME_MAX);
            ctx->ws_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_bazel_add_rule(amni_bazel_ctx_t* ctx, const char* ws, const char* label){
    if(!ctx||!ws||!label||!label[0])return 0;
    int wi=amni_bazel_find_ws(ctx,ws);
    if(wi<0){ctx->rejected_no_ws++;return 0;}
    if(amni_bazel_find_rule(ctx,(uint32_t)wi,label)>=0){ctx->rejected_dup_rule++;return 0;}
    for(uint32_t i=0;i<AMNI_BAZEL_RULE_MAX;i++){
        if(!ctx->rules[i].in_use){
            ctx->rules[i].in_use=1u;ctx->rules[i].ws_idx=(uint32_t)wi;
            amni_bazel_cpy(ctx->rules[i].label,label,AMNI_BAZEL_NAME_MAX);
            ctx->rule_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_bazel_build(amni_bazel_ctx_t* ctx, const char* ws, const char* label){
    if(!ctx||!ws||!label)return 0u;
    int wi=amni_bazel_find_ws(ctx,ws);
    if(wi<0){ctx->rejected_no_ws++;return 0u;}
    int ri=amni_bazel_find_rule(ctx,(uint32_t)wi,label);
    if(ri<0){ctx->rejected_no_rule++;return 0u;}
    for(uint32_t i=0;i<AMNI_BAZEL_ART_MAX;i++){
        if(!ctx->artifacts[i].in_use){
            ctx->artifacts[i].in_use=1u;ctx->artifacts[i].id=ctx->next_id++;ctx->artifacts[i].rule_idx=(uint32_t)ri;
            ctx->builds++;
            return ctx->artifacts[i].id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_bazel_test(amni_bazel_ctx_t* ctx, const char* ws, const char* label){
    if(!ctx||!ws||!label)return 0;
    int wi=amni_bazel_find_ws(ctx,ws);
    if(wi<0){ctx->rejected_no_ws++;return 0;}
    int ri=amni_bazel_find_rule(ctx,(uint32_t)wi,label);
    if(ri<0){ctx->rejected_no_rule++;return 0;}
    ctx->tests++;return 1;
}
int amni_bazel_clean(amni_bazel_ctx_t* ctx){
    if(!ctx)return 0;
    uint32_t freed=0u;
    for(uint32_t i=0;i<AMNI_BAZEL_ART_MAX;i++)if(ctx->artifacts[i].in_use){ctx->artifacts[i].in_use=0u;freed++;}
    ctx->cleans++;return (int)freed;
}
