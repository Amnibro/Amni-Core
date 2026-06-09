#include <string.h>
#include "amni_core/software_center.h"
static int amni_swc_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_swc_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_swc_ver_cmp(const char* a, const char* b){
    uint32_t i=0,j=0;
    while(a[i]||b[j]){
        uint32_t na=0,nb=0;
        while(a[i]>='0'&&a[i]<='9'){na=na*10u+(uint32_t)(a[i]-'0');i++;}
        while(b[j]>='0'&&b[j]<='9'){nb=nb*10u+(uint32_t)(b[j]-'0');j++;}
        if(na!=nb)return na<nb?-1:1;
        if(a[i]=='.')i++;
        if(b[j]=='.')j++;
        if(a[i]==0&&b[j]==0)return 0;
        if(a[i]==0)return -1;
        if(b[j]==0)return 1;
    }
    return 0;
}
void amni_swc_init(amni_swc_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_swc_entry_t* amni_swc_find(amni_swc_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_SWC_MAX;i++)if(ctx->entries[i].in_use&&amni_swc_streq(ctx->entries[i].name,name))return &ctx->entries[i];
    return 0;
}
uint32_t amni_swc_install(amni_swc_ctx_t* ctx, const char* name, const char* version){
    if(!ctx||!name||!name[0]||!version||!version[0])return 0u;
    if(amni_swc_find(ctx,name)){ctx->rejected_already_installed++;return 0u;}
    for(uint32_t i=0;i<AMNI_SWC_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_swc_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            e->id=ctx->next_id++;
            amni_swc_strcpy(e->name,name,AMNI_SWC_NAME_MAX);
            amni_swc_strcpy(e->version,version,AMNI_SWC_VERSION_MAX);
            ctx->installs++;
            return e->id;
        }
    }
    return 0u;
}
int amni_swc_remove(amni_swc_ctx_t* ctx, const char* name){
    amni_swc_entry_t* e=amni_swc_find(ctx,name);
    if(!e){if(ctx)ctx->rejected_not_installed++;return 0;}
    memset(e,0,sizeof(*e));
    ctx->removes++;
    return 1;
}
int amni_swc_upgrade(amni_swc_ctx_t* ctx, const char* name, const char* candidate_version){
    amni_swc_entry_t* e=amni_swc_find(ctx,name);
    if(!e){if(ctx)ctx->rejected_not_installed++;return 0;}
    if(!candidate_version||!candidate_version[0])return 0;
    if(amni_swc_ver_cmp(candidate_version,e->version)<=0){ctx->rejected_no_newer++;return 0;}
    amni_swc_strcpy(e->version,candidate_version,AMNI_SWC_VERSION_MAX);
    ctx->upgrades++;
    return 1;
}
uint32_t amni_swc_count(const amni_swc_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SWC_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
