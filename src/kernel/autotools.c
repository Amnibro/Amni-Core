#include <string.h>
#include "amni_core/autotools.h"
static void amni_auto_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_auto_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_auto_init(amni_auto_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static int amni_auto_find(const amni_auto_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_AUTO_PKG_MAX;i++)if(ctx->pkgs[i].in_use&&amni_auto_eq(ctx->pkgs[i].name,name))return (int)i;
    return -1;
}
int amni_auto_add(amni_auto_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_auto_find(ctx,name)>=0){ctx->rejected_dup_pkg++;return 0;}
    for(uint32_t i=0;i<AMNI_AUTO_PKG_MAX;i++){
        if(!ctx->pkgs[i].in_use){
            amni_auto_pkg_t* p=&ctx->pkgs[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;p->phase=AMNI_AUTO_PHASE_INIT;
            amni_auto_cpy(p->name,name,AMNI_AUTO_NAME_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_auto_configure(amni_auto_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    int pi=amni_auto_find(ctx,name);
    if(pi<0){ctx->rejected_no_pkg++;return 0;}
    if(ctx->pkgs[pi].phase!=AMNI_AUTO_PHASE_INIT){ctx->rejected_bad_phase++;return 0;}
    ctx->pkgs[pi].phase=AMNI_AUTO_PHASE_CONFIGURED;ctx->configures++;return 1;
}
int amni_auto_make(amni_auto_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    int pi=amni_auto_find(ctx,name);
    if(pi<0){ctx->rejected_no_pkg++;return 0;}
    if(ctx->pkgs[pi].phase!=AMNI_AUTO_PHASE_CONFIGURED){ctx->rejected_bad_phase++;return 0;}
    ctx->pkgs[pi].phase=AMNI_AUTO_PHASE_MADE;ctx->makes++;return 1;
}
int amni_auto_install(amni_auto_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    int pi=amni_auto_find(ctx,name);
    if(pi<0){ctx->rejected_no_pkg++;return 0;}
    if(ctx->pkgs[pi].phase!=AMNI_AUTO_PHASE_MADE){ctx->rejected_bad_phase++;return 0;}
    ctx->pkgs[pi].phase=AMNI_AUTO_PHASE_INSTALLED;ctx->installs++;return 1;
}
