#include <string.h>
#include "amni_core/ssh.h"
static void cp_str(char* d, const char* s, uint32_t cap){
    if(!s){d[0]='\0';return;}
    uint32_t i=0u;
    for(;i<cap-1u&&s[i];i++)d[i]=s[i];
    d[i]='\0';
}
void amni_ssh_init(amni_ssh_ctx_t* ctx, uint32_t host_key_type){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
    ctx->host_key_type=host_key_type;
}
amni_ssh_session_t* amni_ssh_session_find(amni_ssh_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_SSH_SESSIONS_MAX;i++)if(ctx->sessions[i].in_use&&ctx->sessions[i].id==id)return &ctx->sessions[i];
    return 0;
}
uint32_t amni_ssh_session_open(amni_ssh_ctx_t* ctx, uint32_t client_ip){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_SSH_SESSIONS_MAX;i++){
        if(!ctx->sessions[i].in_use){
            amni_ssh_session_t* s=&ctx->sessions[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;
            s->id=ctx->next_id++;
            s->state=AMNI_SSH_STATE_KEX;
            s->client_ip=client_ip;
            s->opened_at_ms=ctx->now_ms;
            return s->id;
        }
    }
    ctx->rejected_too_many++;
    return 0u;
}
int amni_ssh_kex_complete(amni_ssh_ctx_t* ctx, uint32_t id){
    amni_ssh_session_t* s=amni_ssh_session_find(ctx,id);
    if(!s)return 0;
    if(s->state!=AMNI_SSH_STATE_KEX){ctx->rejected_bad_state++;return 0;}
    s->state=AMNI_SSH_STATE_AUTH;
    ctx->kex_completed++;
    return 1;
}
int amni_ssh_auth_pubkey(amni_ssh_ctx_t* ctx, uint32_t id, const char* user, uint32_t key_type, const uint8_t* key, uint32_t key_len){
    amni_ssh_session_t* s=amni_ssh_session_find(ctx,id);
    if(!s||!user||!key||key_len==0u||key_len>AMNI_SSH_KEY_MAX)return 0;
    if(s->state!=AMNI_SSH_STATE_AUTH){ctx->rejected_bad_state++;return 0;}
    if(key_type!=AMNI_SSH_KEY_RSA&&key_type!=AMNI_SSH_KEY_ED25519&&key_type!=AMNI_SSH_KEY_ECDSA){ctx->rejected_key_type++;return 0;}
    if(s->attempts>=AMNI_SSH_AUTH_ATTEMPTS_MAX){ctx->auth_failures++;return 0;}
    s->attempts++;
    uint32_t valid=0u;
    for(uint32_t i=0;i<key_len;i++)if(key[i])valid=1u;
    if(!valid){ctx->auth_failures++;return 0;}
    cp_str(s->user,user,AMNI_SSH_USER_MAX);
    s->state=AMNI_SSH_STATE_OPEN;
    ctx->auth_success++;
    return 1;
}
int amni_ssh_session_close(amni_ssh_ctx_t* ctx, uint32_t id){
    amni_ssh_session_t* s=amni_ssh_session_find(ctx,id);
    if(!s)return 0;
    s->state=AMNI_SSH_STATE_CLOSED;
    s->in_use=0u;
    return 1;
}
uint32_t amni_ssh_session_count(const amni_ssh_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SSH_SESSIONS_MAX;i++)if(ctx->sessions[i].in_use)n++;
    return n;
}
