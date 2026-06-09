#include <string.h>
#include "amni_core/dkms.h"
static int amni_dkms_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_dkms_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_dkms_init(amni_dkms_ctx_t* ctx, const char* active_kernel){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    if(active_kernel)amni_dkms_strcpy(ctx->active_kernel,active_kernel,AMNI_DKMS_KVER_MAX);
}
static amni_dkms_rec_t* amni_dkms_find(amni_dkms_ctx_t* ctx, const char* module, const char* version){
    if(!ctx||!module||!version)return 0;
    for(uint32_t i=0;i<AMNI_DKMS_MAX;i++)if(ctx->recs[i].in_use&&amni_dkms_streq(ctx->recs[i].module,module)&&amni_dkms_streq(ctx->recs[i].version,version))return &ctx->recs[i];
    return 0;
}
int amni_dkms_register(amni_dkms_ctx_t* ctx, const char* module, const char* version, const char* kernel){
    if(!ctx||!module||!version||!kernel||!module[0])return 0;
    if(amni_dkms_find(ctx,module,version)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_DKMS_MAX;i++){
        if(!ctx->recs[i].in_use){
            amni_dkms_rec_t* r=&ctx->recs[i];
            memset(r,0,sizeof(*r));
            r->in_use=1u;
            r->state=AMNI_DKMS_STATE_ADDED;
            amni_dkms_strcpy(r->module,module,AMNI_DKMS_NAME_MAX);
            amni_dkms_strcpy(r->version,version,AMNI_DKMS_VER_MAX);
            amni_dkms_strcpy(r->kernel,kernel,AMNI_DKMS_KVER_MAX);
            ctx->registers++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_dkms_build(amni_dkms_ctx_t* ctx, const char* module, const char* version){
    amni_dkms_rec_t* r=amni_dkms_find(ctx,module,version);
    if(!r){if(ctx)ctx->rejected_unknown++;return 0;}
    if(!amni_dkms_streq(r->kernel,ctx->active_kernel)){ctx->rejected_inactive_kernel++;return 0;}
    r->state=AMNI_DKMS_STATE_BUILT;
    ctx->builds++;
    return 1;
}
int amni_dkms_install(amni_dkms_ctx_t* ctx, const char* module, const char* version){
    amni_dkms_rec_t* r=amni_dkms_find(ctx,module,version);
    if(!r){if(ctx)ctx->rejected_unknown++;return 0;}
    if(r->state!=AMNI_DKMS_STATE_BUILT){ctx->rejected_not_built++;return 0;}
    r->state=AMNI_DKMS_STATE_INSTALLED;
    ctx->installs++;
    return 1;
}
int amni_dkms_remove(amni_dkms_ctx_t* ctx, const char* module, const char* version){
    amni_dkms_rec_t* r=amni_dkms_find(ctx,module,version);
    if(!r){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(r,0,sizeof(*r));
    ctx->removes++;
    return 1;
}
uint32_t amni_dkms_count(const amni_dkms_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_DKMS_MAX;i++)if(ctx->recs[i].in_use)n++;
    return n;
}
