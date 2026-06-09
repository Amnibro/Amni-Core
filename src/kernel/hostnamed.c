#include <string.h>
#include "amni_core/hostnamed.h"
static void amni_hostnamed_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_hostnamed_init(amni_hostnamed_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    amni_hostnamed_strcpy(ctx->hostname,"localhost",AMNI_HOSTNAMED_HOSTNAME_MAX);
}
int amni_hostnamed_set_hostname(amni_hostnamed_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    if(!name[0]){ctx->rejected_empty_hostname++;return 0;}
    amni_hostnamed_strcpy(ctx->hostname,name,AMNI_HOSTNAMED_HOSTNAME_MAX);
    ctx->hostname_sets++;
    return 1;
}
int amni_hostnamed_set_pretty(amni_hostnamed_ctx_t* ctx, const char* pretty){
    if(!ctx||!pretty)return 0;
    amni_hostnamed_strcpy(ctx->pretty,pretty,AMNI_HOSTNAMED_PRETTY_MAX);
    ctx->pretty_sets++;
    return 1;
}
int amni_hostnamed_set_icon(amni_hostnamed_ctx_t* ctx, const char* icon){
    if(!ctx||!icon)return 0;
    amni_hostnamed_strcpy(ctx->icon,icon,AMNI_HOSTNAMED_ICON_MAX);
    return 1;
}
int amni_hostnamed_set_chassis(amni_hostnamed_ctx_t* ctx, uint32_t chassis){
    if(!ctx)return 0;
    if(chassis>AMNI_HOSTNAMED_CHASSIS_VM){ctx->rejected_bad_chassis++;return 0;}
    ctx->chassis=chassis;
    ctx->chassis_sets++;
    return 1;
}
const char* amni_hostnamed_hostname(const amni_hostnamed_ctx_t* ctx){
    if(!ctx)return "";
    return ctx->hostname;
}
uint32_t amni_hostnamed_chassis(const amni_hostnamed_ctx_t* ctx){
    if(!ctx)return 0u;
    return ctx->chassis;
}
