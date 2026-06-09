#include <string.h>
#include "amni_core/mac.h"
static int amni_mac_starts_with(const char* s, const char* p){
    uint32_t i=0;while(p[i]){if(s[i]!=p[i])return 0;i++;}return 1;
}
static void amni_mac_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_mac_init(amni_mac_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_mac_profile_t* amni_mac_find(amni_mac_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_MAC_PROFILES_MAX;i++)if(ctx->profiles[i].in_use&&ctx->profiles[i].id==id)return &ctx->profiles[i];
    return 0;
}
uint32_t amni_mac_create(amni_mac_ctx_t* ctx, const char* name, uint32_t mode){
    if(!ctx)return 0u;
    if(mode>AMNI_MAC_MODE_ENFORCING)return 0u;
    for(uint32_t i=0;i<AMNI_MAC_PROFILES_MAX;i++){
        if(!ctx->profiles[i].in_use){
            amni_mac_profile_t* p=&ctx->profiles[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;
            p->id=ctx->next_id++;
            p->mode=mode;
            if(name)amni_mac_strcpy(p->name,name,AMNI_MAC_NAME_MAX);
            return p->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_mac_set_mode(amni_mac_ctx_t* ctx, uint32_t id, uint32_t mode){
    amni_mac_profile_t* p=amni_mac_find(ctx,id);
    if(!p||mode>AMNI_MAC_MODE_ENFORCING)return 0;
    p->mode=mode;
    return 1;
}
int amni_mac_add_rule(amni_mac_ctx_t* ctx, uint32_t id, const char* path_prefix, uint32_t allow_ops){
    amni_mac_profile_t* p=amni_mac_find(ctx,id);
    if(!p||!path_prefix||!path_prefix[0])return 0;
    if(p->rule_count>=AMNI_MAC_RULES_MAX){ctx->rejected_rules_full++;return 0;}
    amni_mac_rule_t* r=&p->rules[p->rule_count++];
    r->in_use=1u;
    amni_mac_strcpy(r->path_prefix,path_prefix,AMNI_MAC_PATH_MAX);
    r->allow_ops=allow_ops;
    return 1;
}
int amni_mac_check(amni_mac_ctx_t* ctx, uint32_t id, const char* path, uint32_t op){
    amni_mac_profile_t* p=amni_mac_find(ctx,id);
    if(!p||!path)return 0;
    int allowed=0;
    for(uint32_t i=0;i<p->rule_count;i++){
        if(p->rules[i].in_use&&amni_mac_starts_with(path,p->rules[i].path_prefix)){
            if((p->rules[i].allow_ops&op)==op){allowed=1;break;}
        }
    }
    if(p->mode==AMNI_MAC_MODE_PERMISSIVE){p->allows++;return 1;}
    if(allowed){p->allows++;return 1;}
    p->denies++;
    return 0;
}
