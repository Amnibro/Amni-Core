#include <string.h>
#include "amni_core/vault.h"
static void amni_vault_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_vault_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_vault_init(amni_vault_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_lease=1u;ctx->sealed=1u;}}
int amni_vault_unseal(amni_vault_ctx_t* ctx){
    if(!ctx)return 0;
    ctx->sealed=0u;ctx->unseals++;return 1;
}
int amni_vault_seal(amni_vault_ctx_t* ctx){
    if(!ctx)return 0;
    ctx->sealed=1u;ctx->seals++;return 1;
}
static amni_vault_secret_t* amni_vault_find(amni_vault_ctx_t* ctx, const char* path){
    for(uint32_t i=0;i<AMNI_VAULT_SECRET_MAX;i++)if(ctx->secrets[i].in_use&&amni_vault_eq(ctx->secrets[i].path,path))return &ctx->secrets[i];
    return 0;
}
int amni_vault_write(amni_vault_ctx_t* ctx, const char* path, const char* val){
    if(!ctx||!path||!val)return 0;
    if(ctx->sealed){ctx->rejected_sealed++;return 0;}
    if(!path[0]){ctx->rejected_empty_path++;return 0;}
    amni_vault_secret_t* e=amni_vault_find(ctx,path);
    if(e){
        amni_vault_cpy(e->val,val,AMNI_VAULT_VAL_MAX);
        e->version++;ctx->writes++;return 1;
    }
    for(uint32_t i=0;i<AMNI_VAULT_SECRET_MAX;i++){
        if(!ctx->secrets[i].in_use){
            amni_vault_secret_t* s=&ctx->secrets[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;s->version=1u;
            amni_vault_cpy(s->path,path,AMNI_VAULT_NAME_MAX);
            amni_vault_cpy(s->val,val,AMNI_VAULT_VAL_MAX);
            ctx->writes++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_vault_read(amni_vault_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0;
    if(ctx->sealed){ctx->rejected_sealed++;return 0;}
    amni_vault_secret_t* e=amni_vault_find(ctx,path);
    if(!e){ctx->rejected_no_secret++;return 0;}
    ctx->reads++;return 1;
}
uint32_t amni_vault_lease(amni_vault_ctx_t* ctx, const char* path, uint32_t ttl_s){
    if(!ctx||!path)return 0u;
    if(ctx->sealed){ctx->rejected_sealed++;return 0u;}
    amni_vault_secret_t* e=amni_vault_find(ctx,path);
    if(!e){ctx->rejected_no_secret++;return 0u;}
    uint32_t si=(uint32_t)(e-ctx->secrets);
    for(uint32_t i=0;i<AMNI_VAULT_LEASE_MAX;i++){
        if(!ctx->leases[i].in_use){
            amni_vault_lease_t* l=&ctx->leases[i];
            memset(l,0,sizeof(*l));
            l->in_use=1u;l->id=ctx->next_lease++;l->secret_idx=si;l->ttl_s=ttl_s;
            ctx->lease_issues++;
            return l->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_vault_revoke(amni_vault_ctx_t* ctx, uint32_t lease_id){
    if(!ctx||lease_id==0u)return 0;
    for(uint32_t i=0;i<AMNI_VAULT_LEASE_MAX;i++){
        if(ctx->leases[i].in_use&&ctx->leases[i].id==lease_id){
            ctx->leases[i].revoked=1u;ctx->leases[i].in_use=0u;
            ctx->lease_revokes++;return 1;
        }
    }
    ctx->rejected_unknown_lease++;
    return 0;
}
