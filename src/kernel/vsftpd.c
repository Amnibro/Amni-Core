#include <string.h>
#include "amni_core/vsftpd.h"
static void amni_vsftpd_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_vsftpd_init(amni_vsftpd_ctx_t* ctx, uint32_t anon_allowed){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;ctx->anon_allowed=anon_allowed?1u:0u;
}
uint32_t amni_vsftpd_connect(amni_vsftpd_ctx_t* ctx, const char* user, uint32_t anonymous){
    if(!ctx||!user||!user[0])return 0u;
    if(anonymous&&!ctx->anon_allowed){ctx->rejected_anon_denied++;return 0u;}
    for(uint32_t i=0;i<AMNI_VSFTPD_MAX;i++){
        if(!ctx->sess[i].in_use){
            amni_vsftpd_sess_t* s=&ctx->sess[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;s->id=ctx->next_id++;s->anonymous=anonymous?1u:0u;s->mode=AMNI_VSFTPD_MODE_PASSIVE;
            amni_vsftpd_cpy(s->user,user,AMNI_VSFTPD_USER_MAX);
            ctx->connects++;
            return s->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_vsftpd_sess_t* amni_vsftpd_find(amni_vsftpd_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_VSFTPD_MAX;i++)if(ctx->sess[i].in_use&&ctx->sess[i].id==id)return &ctx->sess[i];
    return 0;
}
int amni_vsftpd_auth(amni_vsftpd_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_vsftpd_sess_t* s=amni_vsftpd_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    s->authed=1u;ctx->auths++;return 1;
}
int amni_vsftpd_set_mode(amni_vsftpd_ctx_t* ctx, uint32_t id, uint32_t mode){
    if(!ctx)return 0;
    if(mode>AMNI_VSFTPD_MODE_ACTIVE){ctx->rejected_bad_mode++;return 0;}
    amni_vsftpd_sess_t* s=amni_vsftpd_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    s->mode=mode;return 1;
}
int amni_vsftpd_upload(amni_vsftpd_ctx_t* ctx, uint32_t id, uint64_t bytes){
    if(!ctx)return 0;
    amni_vsftpd_sess_t* s=amni_vsftpd_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    if(!s->authed){ctx->rejected_not_authed++;return 0;}
    s->bytes_up+=bytes;ctx->uploads++;return 1;
}
int amni_vsftpd_download(amni_vsftpd_ctx_t* ctx, uint32_t id, uint64_t bytes){
    if(!ctx)return 0;
    amni_vsftpd_sess_t* s=amni_vsftpd_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    if(!s->authed){ctx->rejected_not_authed++;return 0;}
    s->bytes_down+=bytes;ctx->downloads++;return 1;
}
int amni_vsftpd_close(amni_vsftpd_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_vsftpd_sess_t* s=amni_vsftpd_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    s->in_use=0u;ctx->closes++;return 1;
}
