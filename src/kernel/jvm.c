#include <string.h>
#include "amni_core/jvm.h"
static void amni_jvm_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_jvm_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_jvm_init(amni_jvm_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_jvm_find_class(const amni_jvm_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_JVM_CLASS_MAX;i++)if(ctx->classes[i].in_use&&amni_jvm_eq(ctx->classes[i].name,name))return (int)i;
    return -1;
}
int amni_jvm_load_class(amni_jvm_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_jvm_find_class(ctx,name)>=0){ctx->rejected_dup_class++;return 0;}
    for(uint32_t i=0;i<AMNI_JVM_CLASS_MAX;i++){
        if(!ctx->classes[i].in_use){
            ctx->classes[i].in_use=1u;ctx->classes[i].version=1u;
            amni_jvm_cpy(ctx->classes[i].name,name,AMNI_JVM_NAME_MAX);
            ctx->class_loads++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_jvm_instantiate(amni_jvm_ctx_t* ctx, const char* class_name){
    if(!ctx||!class_name)return 0u;
    int ci=amni_jvm_find_class(ctx,class_name);
    if(ci<0){ctx->rejected_no_class++;return 0u;}
    for(uint32_t i=0;i<AMNI_JVM_OBJ_MAX;i++){
        if(!ctx->objects[i].in_use){
            amni_jvm_obj_t* o=&ctx->objects[i];
            memset(o,0,sizeof(*o));
            o->in_use=1u;o->id=ctx->next_id++;o->class_idx=(uint32_t)ci;
            ctx->instantiates++;
            return o->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_jvm_obj_t* amni_jvm_find_obj(amni_jvm_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_JVM_OBJ_MAX;i++)if(ctx->objects[i].in_use&&ctx->objects[i].id==id)return &ctx->objects[i];
    return 0;
}
int amni_jvm_invoke(amni_jvm_ctx_t* ctx, uint32_t obj_id){
    if(!ctx||obj_id==0u)return 0;
    amni_jvm_obj_t* o=amni_jvm_find_obj(ctx,obj_id);
    if(!o){ctx->rejected_unknown_obj++;return 0;}
    o->invokes++;ctx->invokes++;return 1;
}
int amni_jvm_unload(amni_jvm_ctx_t* ctx, uint32_t obj_id){
    if(!ctx||obj_id==0u)return 0;
    amni_jvm_obj_t* o=amni_jvm_find_obj(ctx,obj_id);
    if(!o){ctx->rejected_unknown_obj++;return 0;}
    o->in_use=0u;ctx->unloads++;return 1;
}
