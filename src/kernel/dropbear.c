#include <string.h>
#include "amni_core/dropbear.h"
static int amni_dropbear_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_dropbear_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_dropbear_init(amni_dropbear_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
static amni_dropbear_sess_t* amni_dropbear_find(amni_dropbear_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_DROPBEAR_MAX;i++)if(ctx->sess[i].in_use&&ctx->sess[i].session_id==id)return &ctx->sess[i];
    return 0;
}
static amni_dropbear_sess_t* amni_dropbear_find_pair(amni_dropbear_ctx_t* ctx, const char* user, const char* addr){
    for(uint32_t i=0;i<AMNI_DROPBEAR_MAX;i++)if(ctx->sess[i].in_use&&amni_dropbear_streq(ctx->sess[i].user,user)&&amni_dropbear_streq(ctx->sess[i].addr,addr))return &ctx->sess[i];
    return 0;
}
uint32_t amni_dropbear_open(amni_dropbear_ctx_t* ctx, const char* user, const char* addr, uint32_t auth_method){
    if(!ctx||!user||!addr||!user[0]||!addr[0])return 0u;
    if(auth_method>AMNI_DROPBEAR_AUTH_PUBKEY){ctx->rejected_bad_auth++;return 0u;}
    if(amni_dropbear_find_pair(ctx,user,addr)){ctx->rejected_dup++;return 0u;}
    for(uint32_t i=0;i<AMNI_DROPBEAR_MAX;i++){
        if(!ctx->sess[i].in_use){
            amni_dropbear_sess_t* s=&ctx->sess[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;s->session_id=ctx->next_id++;s->auth_method=auth_method;
            amni_dropbear_strcpy(s->user,user,AMNI_DROPBEAR_USER_MAX);
            amni_dropbear_strcpy(s->addr,addr,AMNI_DROPBEAR_ADDR_MAX);
            ctx->opens++;
            return s->session_id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_dropbear_auth(amni_dropbear_ctx_t* ctx, uint32_t session_id){
    amni_dropbear_sess_t* s=amni_dropbear_find(ctx,session_id);
    if(!s){if(ctx)ctx->rejected_unknown++;return 0;}
    s->authed=1u;ctx->auths++;return 1;
}
int amni_dropbear_exec(amni_dropbear_ctx_t* ctx, uint32_t session_id){
    amni_dropbear_sess_t* s=amni_dropbear_find(ctx,session_id);
    if(!s){if(ctx)ctx->rejected_unknown++;return 0;}
    if(!s->authed){ctx->rejected_not_authed++;return 0;}
    s->channel_count++;ctx->execs++;return 1;
}
int amni_dropbear_close(amni_dropbear_ctx_t* ctx, uint32_t session_id){
    amni_dropbear_sess_t* s=amni_dropbear_find(ctx,session_id);
    if(!s){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(s,0,sizeof(*s));ctx->closes++;return 1;
}
uint32_t amni_dropbear_count(const amni_dropbear_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_DROPBEAR_MAX;i++)if(ctx->sess[i].in_use)n++;
    return n;
}
