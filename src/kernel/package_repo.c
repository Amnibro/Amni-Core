#include <string.h>
#include "amni_core/package_repo.h"
static int amni_pkg_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static int amni_pkg_stricontains(const char* hay, const char* needle){
    if(!needle[0])return 1;
    for(uint32_t i=0;hay[i];i++){
        uint32_t k=0;
        while(needle[k]){
            char h=hay[i+k];
            if(!h)return 0;
            char a=h>='A'&&h<='Z'?h+32:h;
            char b=needle[k]>='A'&&needle[k]<='Z'?needle[k]+32:needle[k];
            if(a!=b)break;
            k++;
        }
        if(!needle[k])return 1;
    }
    return 0;
}
static void amni_pkg_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_pkg_ver_cmp(const char* a, const char* b){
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
void amni_pkgrepo_init(amni_pkgrepo_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_pkgrepo_entry_t* amni_pkgrepo_find(amni_pkgrepo_ctx_t* ctx, const char* name, const char* version){
    if(!ctx||!name||!version)return 0;
    for(uint32_t i=0;i<AMNI_PKGREPO_MAX;i++){
        amni_pkgrepo_entry_t* e=&ctx->entries[i];
        if(e->in_use&&amni_pkg_streq(e->name,name)&&amni_pkg_streq(e->version,version))return e;
    }
    return 0;
}
uint32_t amni_pkgrepo_add(amni_pkgrepo_ctx_t* ctx, const char* name, const char* version, const char* desc, uint32_t size_kb){
    if(!ctx||!name||!name[0]||!version||!version[0]||!desc)return 0u;
    if(amni_pkgrepo_find(ctx,name,version)){ctx->rejected_dup++;return 0u;}
    for(uint32_t i=0;i<AMNI_PKGREPO_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_pkgrepo_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            e->id=ctx->next_id++;
            amni_pkg_strcpy(e->name,name,AMNI_PKGREPO_NAME_MAX);
            amni_pkg_strcpy(e->version,version,AMNI_PKGREPO_VERSION_MAX);
            amni_pkg_strcpy(e->desc,desc,AMNI_PKGREPO_DESC_MAX);
            e->size_kb=size_kb;
            ctx->adds++;
            return e->id;
        }
    }
    return 0u;
}
amni_pkgrepo_entry_t* amni_pkgrepo_find_latest(amni_pkgrepo_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    amni_pkgrepo_entry_t* best=0;
    for(uint32_t i=0;i<AMNI_PKGREPO_MAX;i++){
        amni_pkgrepo_entry_t* e=&ctx->entries[i];
        if(!e->in_use||!amni_pkg_streq(e->name,name))continue;
        if(!best||amni_pkg_ver_cmp(e->version,best->version)>0)best=e;
    }
    return best;
}
uint32_t amni_pkgrepo_search(amni_pkgrepo_ctx_t* ctx, const char* query, amni_pkgrepo_entry_t** out, uint32_t cap){
    if(!ctx||!query||!out||cap==0u)return 0u;
    ctx->searches++;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_PKGREPO_MAX&&n<cap;i++){
        amni_pkgrepo_entry_t* e=&ctx->entries[i];
        if(!e->in_use)continue;
        if(amni_pkg_stricontains(e->name,query)||amni_pkg_stricontains(e->desc,query))out[n++]=e;
    }
    return n;
}
int amni_pkgrepo_remove(amni_pkgrepo_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_PKGREPO_MAX;i++){
        if(ctx->entries[i].in_use&&ctx->entries[i].id==id){
            memset(&ctx->entries[i],0,sizeof(ctx->entries[i]));
            ctx->removes++;
            return 1;
        }
    }
    return 0;
}
uint32_t amni_pkgrepo_count(const amni_pkgrepo_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_PKGREPO_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
