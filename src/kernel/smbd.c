#include <string.h>
#include "amni_core/smbd.h"
static void amni_smbd_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_smbd_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_smbd_init(amni_smbd_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
uint32_t amni_smbd_connect(amni_smbd_ctx_t* ctx, const char* user, const char* share){
    if(!ctx||!user||!share||!user[0])return 0u;
    if(!share[0]){ctx->rejected_bad_share++;return 0u;}
    for(uint32_t i=0;i<AMNI_SMBD_MAX;i++){
        amni_smbd_sess_t* s=&ctx->sess[i];
        if(s->in_use&&amni_smbd_eq(s->user,user)&&amni_smbd_eq(s->share,share)){ctx->rejected_dup_session++;return 0u;}
    }
    for(uint32_t i=0;i<AMNI_SMBD_MAX;i++){
        if(!ctx->sess[i].in_use){
            amni_smbd_sess_t* s=&ctx->sess[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;s->id=ctx->next_id++;
            amni_smbd_cpy(s->user,user,AMNI_SMBD_USER_MAX);
            amni_smbd_cpy(s->share,share,AMNI_SMBD_SHARE_MAX);
            ctx->connects++;
            return s->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_smbd_sess_t* amni_smbd_find(amni_smbd_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_SMBD_MAX;i++)if(ctx->sess[i].in_use&&ctx->sess[i].id==id)return &ctx->sess[i];
    return 0;
}
int amni_smbd_auth(amni_smbd_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_smbd_sess_t* s=amni_smbd_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    s->authed=1u;ctx->auths++;return 1;
}
int amni_smbd_read(amni_smbd_ctx_t* ctx, uint32_t id, uint64_t bytes){
    if(!ctx)return 0;
    amni_smbd_sess_t* s=amni_smbd_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    if(!s->authed){ctx->rejected_not_authed++;return 0;}
    s->bytes_tx+=bytes;ctx->reads++;return 1;
}
int amni_smbd_write(amni_smbd_ctx_t* ctx, uint32_t id, uint64_t bytes){
    if(!ctx)return 0;
    amni_smbd_sess_t* s=amni_smbd_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    if(!s->authed){ctx->rejected_not_authed++;return 0;}
    s->bytes_rx+=bytes;ctx->writes++;return 1;
}
int amni_smbd_disconnect(amni_smbd_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_smbd_sess_t* s=amni_smbd_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    s->in_use=0u;ctx->disconnects++;return 1;
}
uint32_t amni_smbd_active(const amni_smbd_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SMBD_MAX;i++)if(ctx->sess[i].in_use)n++;
    return n;
}
