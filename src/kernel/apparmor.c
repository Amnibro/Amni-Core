#include <string.h>
#include "amni_core/apparmor.h"
static void amni_aa_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_aa_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
static int amni_aa_starts(const char* s, const char* pfx){
    uint32_t i=0;while(pfx[i]){if(s[i]!=pfx[i])return 0;i++;}return 1;
}
static int amni_aa_valid(uint32_t m){return m<=AMNI_AA_MODE_DISABLED;}
void amni_aa_init(amni_aa_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_aa_load(amni_aa_ctx_t* ctx, const char* name, const char* path_prefix, uint32_t mode){
    if(!ctx||!name||!name[0]||!path_prefix)return 0;
    if(!amni_aa_valid(mode)){ctx->rejected_bad_mode++;return 0;}
    for(uint32_t i=0;i<AMNI_AA_MAX;i++)
        if(ctx->profiles[i].in_use&&amni_aa_eq(ctx->profiles[i].name,name)){ctx->rejected_dup_profile++;return 0;}
    for(uint32_t i=0;i<AMNI_AA_MAX;i++){
        if(!ctx->profiles[i].in_use){
            amni_aa_profile_t* p=&ctx->profiles[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;p->mode=mode;
            amni_aa_cpy(p->name,name,AMNI_AA_NAME_MAX);
            amni_aa_cpy(p->path_prefix,path_prefix,AMNI_AA_PATH_MAX);
            ctx->loads++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
static amni_aa_profile_t* amni_aa_find(amni_aa_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_AA_MAX;i++)if(ctx->profiles[i].in_use&&amni_aa_eq(ctx->profiles[i].name,name))return &ctx->profiles[i];
    return 0;
}
int amni_aa_set_mode(amni_aa_ctx_t* ctx, const char* name, uint32_t mode){
    if(!ctx||!name)return 0;
    if(!amni_aa_valid(mode)){ctx->rejected_bad_mode++;return 0;}
    amni_aa_profile_t* p=amni_aa_find(ctx,name);
    if(!p){ctx->rejected_no_match++;return 0;}
    p->mode=mode;ctx->mode_changes++;return 1;
}
int amni_aa_check(amni_aa_ctx_t* ctx, const char* name, const char* path){
    if(!ctx||!name||!path)return 0;
    amni_aa_profile_t* p=amni_aa_find(ctx,name);
    if(!p){ctx->rejected_no_match++;return 0;}
    if(p->mode==AMNI_AA_MODE_DISABLED){p->allows++;return 1;}
    int match=amni_aa_starts(path,p->path_prefix);
    if(match){p->allows++;return 1;}
    if(p->mode==AMNI_AA_MODE_COMPLAIN){p->allows++;return 1;}
    p->denies++;return 0;
}
uint32_t amni_aa_count(const amni_aa_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_AA_MAX;i++)if(ctx->profiles[i].in_use)n++;
    return n;
}
