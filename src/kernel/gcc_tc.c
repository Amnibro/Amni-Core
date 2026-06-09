#include <string.h>
#include "amni_core/gcc_tc.h"
static void amni_gcc_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_gcc_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_gcc_init(amni_gcc_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_gcc_find_tu(const amni_gcc_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_GCC_TU_MAX;i++)if(ctx->tus[i].in_use&&amni_gcc_eq(ctx->tus[i].name,name))return (int)i;
    return -1;
}
static int amni_gcc_find_exe(const amni_gcc_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_GCC_EXE_MAX;i++)if(ctx->exes[i].in_use&&amni_gcc_eq(ctx->exes[i].name,name))return (int)i;
    return -1;
}
int amni_gcc_add_tu(amni_gcc_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_gcc_find_tu(ctx,name)>=0){ctx->rejected_dup_tu++;return 0;}
    for(uint32_t i=0;i<AMNI_GCC_TU_MAX;i++){
        if(!ctx->tus[i].in_use){
            ctx->tus[i].in_use=1u;
            amni_gcc_cpy(ctx->tus[i].name,name,AMNI_GCC_NAME_MAX);
            ctx->tu_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_gcc_compile(amni_gcc_ctx_t* ctx, const char* tu){
    if(!ctx||!tu)return 0u;
    int ti=amni_gcc_find_tu(ctx,tu);
    if(ti<0){ctx->rejected_no_tu++;return 0u;}
    for(uint32_t i=0;i<AMNI_GCC_OBJ_MAX;i++){
        if(!ctx->objs[i].in_use){
            ctx->objs[i].in_use=1u;ctx->objs[i].id=ctx->next_id++;ctx->objs[i].tu_idx=(uint32_t)ti;
            ctx->compiles++;
            return ctx->objs[i].id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static int amni_gcc_find_obj(const amni_gcc_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_GCC_OBJ_MAX;i++)if(ctx->objs[i].in_use&&ctx->objs[i].id==id)return (int)i;
    return -1;
}
int amni_gcc_link(amni_gcc_ctx_t* ctx, const char* exe, const uint32_t* obj_ids, uint32_t n){
    if(!ctx||!exe||!exe[0]||!obj_ids||n==0u)return 0;
    if(amni_gcc_find_exe(ctx,exe)>=0){ctx->rejected_dup_exe++;return 0;}
    for(uint32_t i=0;i<n;i++)if(amni_gcc_find_obj(ctx,obj_ids[i])<0){ctx->rejected_no_obj++;return 0;}
    for(uint32_t i=0;i<AMNI_GCC_EXE_MAX;i++){
        if(!ctx->exes[i].in_use){
            amni_gcc_exe_t* e=&ctx->exes[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;e->obj_count=n;
            amni_gcc_cpy(e->name,exe,AMNI_GCC_NAME_MAX);
            ctx->links++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
