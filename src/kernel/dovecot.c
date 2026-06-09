#include <string.h>
#include "amni_core/dovecot.h"
static void amni_dovecot_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_dovecot_init(amni_dovecot_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
uint32_t amni_dovecot_connect(amni_dovecot_ctx_t* ctx, const char* user, uint32_t proto){
    if(!ctx||!user)return 0u;
    if(!user[0]){ctx->rejected_empty_user++;return 0u;}
    if(proto>AMNI_DOVECOT_PROTO_POP3){ctx->rejected_bad_proto++;return 0u;}
    for(uint32_t i=0;i<AMNI_DOVECOT_MAX;i++){
        if(!ctx->sess[i].in_use){
            amni_dovecot_sess_t* s=&ctx->sess[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;s->id=ctx->next_id++;s->proto=proto;
            amni_dovecot_cpy(s->user,user,AMNI_DOVECOT_USER_MAX);
            ctx->connects++;
            return s->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_dovecot_sess_t* amni_dovecot_find(amni_dovecot_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_DOVECOT_MAX;i++)if(ctx->sess[i].in_use&&ctx->sess[i].id==id)return &ctx->sess[i];
    return 0;
}
int amni_dovecot_auth(amni_dovecot_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_dovecot_sess_t* s=amni_dovecot_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    s->authed=1u;ctx->auths++;return 1;
}
int amni_dovecot_fetch(amni_dovecot_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_dovecot_sess_t* s=amni_dovecot_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    if(!s->authed){ctx->rejected_not_authed++;return 0;}
    s->fetches++;ctx->fetches_total++;return 1;
}
int amni_dovecot_close(amni_dovecot_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_dovecot_sess_t* s=amni_dovecot_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    s->in_use=0u;ctx->closes++;return 1;
}
