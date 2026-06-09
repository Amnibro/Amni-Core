#include <string.h>
#include "amni_core/wm_rules.h"
static int amni_wmr_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_wmr_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_wmr_init(amni_wmr_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_seq=1u;
}
static amni_wmr_rule_t* amni_wmr_find(amni_wmr_ctx_t* ctx, const char* class_pattern, const char* title_pattern){
    if(!ctx||!class_pattern||!title_pattern)return 0;
    for(uint32_t i=0;i<AMNI_WMR_MAX;i++)if(ctx->rules[i].in_use&&amni_wmr_streq(ctx->rules[i].class_pattern,class_pattern)&&amni_wmr_streq(ctx->rules[i].title_pattern,title_pattern))return &ctx->rules[i];
    return 0;
}
int amni_wmr_add(amni_wmr_ctx_t* ctx, const char* class_pattern, const char* title_pattern, uint32_t placement, uint32_t workspace){
    if(!ctx||!class_pattern||!title_pattern)return 0;
    if(!class_pattern[0]){ctx->rejected_empty_class++;return 0;}
    for(uint32_t i=0;i<AMNI_WMR_MAX;i++){
        if(!ctx->rules[i].in_use){
            amni_wmr_rule_t* r=&ctx->rules[i];
            memset(r,0,sizeof(*r));
            r->in_use=1u;
            r->seq=ctx->next_seq++;
            r->placement=placement;
            r->workspace=workspace;
            amni_wmr_strcpy(r->class_pattern,class_pattern,AMNI_WMR_CLASS_MAX);
            amni_wmr_strcpy(r->title_pattern,title_pattern,AMNI_WMR_TITLE_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_wmr_remove(amni_wmr_ctx_t* ctx, const char* class_pattern, const char* title_pattern){
    amni_wmr_rule_t* r=amni_wmr_find(ctx,class_pattern,title_pattern);
    if(!r){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(r,0,sizeof(*r));
    ctx->removes++;
    return 1;
}
static int amni_wmr_pattern_match(const char* pat, const char* s){
    if(!pat[0])return 1;
    return amni_wmr_streq(pat,s);
}
const amni_wmr_rule_t* amni_wmr_match(amni_wmr_ctx_t* ctx, const char* class_name, const char* title){
    if(!ctx||!class_name||!title){if(ctx)ctx->misses++;return 0;}
    amni_wmr_rule_t* best=0;
    uint32_t best_seq=0xFFFFFFFFu;
    for(uint32_t i=0;i<AMNI_WMR_MAX;i++){
        amni_wmr_rule_t* r=&ctx->rules[i];
        if(!r->in_use)continue;
        if(!amni_wmr_pattern_match(r->class_pattern,class_name))continue;
        if(!amni_wmr_pattern_match(r->title_pattern,title))continue;
        if(r->seq<best_seq){best=r;best_seq=r->seq;}
    }
    if(!best){ctx->misses++;return 0;}
    ctx->matches++;
    return best;
}
uint32_t amni_wmr_count(const amni_wmr_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_WMR_MAX;i++)if(ctx->rules[i].in_use)n++;
    return n;
}
