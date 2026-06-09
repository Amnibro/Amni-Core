#ifndef AMNI_CORE_JVM_H
#define AMNI_CORE_JVM_H
#include <stdint.h>
#define AMNI_JVM_CLASS_MAX 16
#define AMNI_JVM_OBJ_MAX 16
#define AMNI_JVM_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_JVM_NAME_MAX];
    uint32_t version;
}amni_jvm_class_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t class_idx;
    uint64_t invokes;
}amni_jvm_obj_t;
typedef struct{
    amni_jvm_class_t classes[AMNI_JVM_CLASS_MAX];
    amni_jvm_obj_t objects[AMNI_JVM_OBJ_MAX];
    uint32_t next_id;
    uint64_t class_loads;
    uint64_t instantiates;
    uint64_t invokes;
    uint64_t unloads;
    uint64_t rejected_dup_class;
    uint64_t rejected_no_class;
    uint64_t rejected_unknown_obj;
    uint64_t rejected_full;
}amni_jvm_ctx_t;
void amni_jvm_init(amni_jvm_ctx_t* ctx);
int amni_jvm_load_class(amni_jvm_ctx_t* ctx, const char* name);
uint32_t amni_jvm_instantiate(amni_jvm_ctx_t* ctx, const char* class_name);
int amni_jvm_invoke(amni_jvm_ctx_t* ctx, uint32_t obj_id);
int amni_jvm_unload(amni_jvm_ctx_t* ctx, uint32_t obj_id);
#endif
