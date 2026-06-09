#include <string.h>
#include "amni_core/xdg_portal.h"
static int amni_portal_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_portal_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_portal_init(amni_portal_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_portal_request(amni_portal_ctx_t* ctx, amni_portal_kind_t kind, const char* app, int grant){
    if(!ctx||!app||!app[0])return 0u;
    if((uint32_t)kind>=AMNI_PORTAL_MAX){ctx->rejected_kind++;return 0u;}
    ctx->requests++;
    for(uint32_t i=0;i<AMNI_PORTAL_PERMS_MAX;i++){
        amni_portal_perm_t* p=&ctx->perms[i];
        if(p->in_use&&p->kind==kind&&amni_portal_streq(p->app,app)){
            p->granted=grant?1u:0u;
            if(grant)ctx->grants++;
            return p->id;
        }
    }
    for(uint32_t i=0;i<AMNI_PORTAL_PERMS_MAX;i++){
        amni_portal_perm_t* p=&ctx->perms[i];
        if(!p->in_use){
            memset(p,0,sizeof(*p));
            p->in_use=1u;
            p->id=ctx->next_id++;
            p->kind=kind;
            amni_portal_strcpy(p->app,app,AMNI_PORTAL_APP_MAX);
            p->granted=grant?1u:0u;
            if(grant)ctx->grants++;
            return p->id;
        }
    }
    return 0u;
}
int amni_portal_revoke(amni_portal_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_PORTAL_PERMS_MAX;i++){
        amni_portal_perm_t* p=&ctx->perms[i];
        if(p->in_use&&p->id==id){
            if(!p->granted){ctx->rejected_unknown++;return 0;}
            p->granted=0u;
            ctx->revokes++;
            return 1;
        }
    }
    ctx->rejected_unknown++;
    return 0;
}
int amni_portal_is_granted(const amni_portal_ctx_t* ctx, amni_portal_kind_t kind, const char* app){
    if(!ctx||!app)return 0;
    for(uint32_t i=0;i<AMNI_PORTAL_PERMS_MAX;i++){
        const amni_portal_perm_t* p=&ctx->perms[i];
        if(p->in_use&&p->kind==kind&&amni_portal_streq(p->app,app))return p->granted?1:0;
    }
    return 0;
}
