#include <string.h>
#include "amni_core/account.h"
#include "amni_core/keccak.h"
static void copy_name(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_ACCT_NAME_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
static uint32_t pwlen(const char* p){
    uint32_t n=0u;
    while(p[n])n++;
    return n;
}
static void derive_hash(const char* password, const uint8_t salt[AMNI_ACCT_SALT_BYTES], uint8_t out[AMNI_ACCT_HASH_BYTES]){
    uint8_t buf[AMNI_ACCT_HASH_BYTES];
    amni_keccak_ctx_t k;
    amni_keccak_init(&k);
    amni_keccak_absorb(&k,salt,AMNI_ACCT_SALT_BYTES);
    amni_keccak_absorb(&k,(const uint8_t*)password,pwlen(password));
    amni_keccak_finalize(&k);
    amni_keccak_squeeze(&k,buf,sizeof(buf));
    for(uint32_t r=1;r<AMNI_ACCT_KDF_ROUNDS;r++){
        amni_keccak_init(&k);
        amni_keccak_absorb(&k,salt,AMNI_ACCT_SALT_BYTES);
        amni_keccak_absorb(&k,buf,sizeof(buf));
        amni_keccak_finalize(&k);
        amni_keccak_squeeze(&k,buf,sizeof(buf));
    }
    memcpy(out,buf,AMNI_ACCT_HASH_BYTES);
}
static int hash_eq_const_time(const uint8_t* a, const uint8_t* b, uint32_t n){
    uint8_t diff=0u;
    for(uint32_t i=0;i<n;i++)diff|=(uint8_t)(a[i]^b[i]);
    return diff==0u;
}
static void synth_salt(amni_acct_ctx_t* ctx, uint8_t salt[AMNI_ACCT_SALT_BYTES]){
    uint64_t t=ctx->now_ms;
    uint64_t mix=ctx->next_uid*0x9E3779B97F4A7C15ull+ctx->next_sid*0xBF58476D1CE4E5B9ull;
    for(uint32_t i=0;i<AMNI_ACCT_SALT_BYTES;i++){
        uint64_t v=t^mix^((uint64_t)i*0xC6BC279692B5C323ull);
        salt[i]=(uint8_t)(v>>((i*7u)&0x3F));
        mix=mix*1103515245ull+12345ull;
    }
}
void amni_acct_init(amni_acct_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_uid=1000u;
    ctx->next_gid=100u;
    ctx->next_sid=1u;
}
uint32_t amni_acct_group_create(amni_acct_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0u;
    for(uint32_t i=0;i<AMNI_ACCT_MAX_GROUPS;i++)if(ctx->groups[i].in_use&&strcmp(ctx->groups[i].name,name)==0)return 0u;
    for(uint32_t i=0;i<AMNI_ACCT_MAX_GROUPS;i++){
        if(ctx->groups[i].in_use)continue;
        ctx->groups[i].gid=ctx->next_gid++;
        ctx->groups[i].in_use=1u;
        copy_name(ctx->groups[i].name,name);
        return ctx->groups[i].gid;
    }
    return 0u;
}
amni_acct_user_t* amni_acct_user_find(amni_acct_ctx_t* ctx, uint32_t uid){
    if(!ctx||uid==0u)return 0;
    for(uint32_t i=0;i<AMNI_ACCT_MAX_USERS;i++)if(ctx->users[i].in_use&&ctx->users[i].uid==uid)return &ctx->users[i];
    return 0;
}
amni_acct_user_t* amni_acct_user_find_name(amni_acct_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_ACCT_MAX_USERS;i++)if(ctx->users[i].in_use&&strcmp(ctx->users[i].name,name)==0)return &ctx->users[i];
    return 0;
}
uint32_t amni_acct_user_create(amni_acct_ctx_t* ctx, const char* name, const char* password, uint32_t caps){
    if(!ctx||!name||!name[0]||!password)return 0u;
    if(amni_acct_user_find_name(ctx,name))return 0u;
    for(uint32_t i=0;i<AMNI_ACCT_MAX_USERS;i++){
        if(ctx->users[i].in_use)continue;
        amni_acct_user_t* u=&ctx->users[i];
        memset(u,0,sizeof(*u));
        u->uid=ctx->next_uid++;
        u->in_use=1u;
        u->caps=caps;
        u->created_ms=ctx->now_ms;
        copy_name(u->name,name);
        synth_salt(ctx,u->salt);
        derive_hash(password,u->salt,u->hash);
        return u->uid;
    }
    return 0u;
}
int amni_acct_user_add_group(amni_acct_ctx_t* ctx, uint32_t uid, uint32_t gid){
    amni_acct_user_t* u=amni_acct_user_find(ctx,uid);
    if(!u||u->group_count>=AMNI_ACCT_MAX_GROUPS_PER_USER)return 0;
    int found=0;
    for(uint32_t i=0;i<AMNI_ACCT_MAX_GROUPS;i++)if(ctx->groups[i].in_use&&ctx->groups[i].gid==gid){found=1;break;}
    if(!found)return 0;
    for(uint32_t i=0;i<u->group_count;i++)if(u->groups[i]==gid)return 0;
    u->groups[u->group_count++]=gid;
    return 1;
}
int amni_acct_user_set_password(amni_acct_ctx_t* ctx, uint32_t uid, const char* password){
    amni_acct_user_t* u=amni_acct_user_find(ctx,uid);
    if(!u||!password)return 0;
    synth_salt(ctx,u->salt);
    derive_hash(password,u->salt,u->hash);
    return 1;
}
int amni_acct_user_lock(amni_acct_ctx_t* ctx, uint32_t uid, int locked){
    amni_acct_user_t* u=amni_acct_user_find(ctx,uid);
    if(!u)return 0;
    u->locked=locked?1u:0u;
    return 1;
}
uint32_t amni_acct_login(amni_acct_ctx_t* ctx, const char* name, const char* password){
    if(!ctx||!name||!password){if(ctx)ctx->logins_fail++;return 0u;}
    amni_acct_user_t* u=amni_acct_user_find_name(ctx,name);
    if(!u||u->locked||(u->caps&AMNI_ACCT_CAP_LOGIN)==0u){ctx->logins_fail++;if(u)u->failed_logins++;return 0u;}
    uint8_t test[AMNI_ACCT_HASH_BYTES];
    derive_hash(password,u->salt,test);
    if(!hash_eq_const_time(test,u->hash,AMNI_ACCT_HASH_BYTES)){ctx->logins_fail++;u->failed_logins++;return 0u;}
    for(uint32_t i=0;i<AMNI_ACCT_MAX_SESSIONS;i++){
        if(ctx->sessions[i].in_use)continue;
        amni_acct_session_t* s=&ctx->sessions[i];
        memset(s,0,sizeof(*s));
        s->sid=ctx->next_sid++;
        s->in_use=1u;
        s->uid=u->uid;
        s->started_ms=ctx->now_ms;
        s->last_active_ms=ctx->now_ms;
        s->caps_effective=u->caps;
        u->last_login_ms=ctx->now_ms;
        ctx->logins_ok++;
        return s->sid;
    }
    ctx->logins_fail++;
    return 0u;
}
int amni_acct_logout(amni_acct_ctx_t* ctx, uint32_t sid){
    amni_acct_session_t* s=amni_acct_session_find(ctx,sid);
    if(!s)return 0;
    s->in_use=0u;
    return 1;
}
amni_acct_session_t* amni_acct_session_find(amni_acct_ctx_t* ctx, uint32_t sid){
    if(!ctx||sid==0u)return 0;
    for(uint32_t i=0;i<AMNI_ACCT_MAX_SESSIONS;i++)if(ctx->sessions[i].in_use&&ctx->sessions[i].sid==sid)return &ctx->sessions[i];
    return 0;
}
int amni_acct_session_has_cap(amni_acct_ctx_t* ctx, uint32_t sid, uint32_t cap){
    amni_acct_session_t* s=amni_acct_session_find(ctx,sid);
    return (s&&(s->caps_effective&cap)==cap)?1:0;
}
void amni_acct_advance(amni_acct_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
