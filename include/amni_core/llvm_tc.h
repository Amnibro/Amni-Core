#ifndef AMNI_CORE_LLVM_TC_H
#define AMNI_CORE_LLVM_TC_H
#include <stdint.h>
#define AMNI_LLVM_TU_MAX 16
#define AMNI_LLVM_IR_MAX 16
#define AMNI_LLVM_OBJ_MAX 16
#define AMNI_LLVM_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_LLVM_NAME_MAX];
}amni_llvm_tu_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t tu_idx;
    uint32_t optimized;
}amni_llvm_ir_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t ir_idx;
}amni_llvm_obj_t;
typedef struct{
    amni_llvm_tu_t tus[AMNI_LLVM_TU_MAX];
    amni_llvm_ir_t irs[AMNI_LLVM_IR_MAX];
    amni_llvm_obj_t objs[AMNI_LLVM_OBJ_MAX];
    uint32_t next_id;
    uint64_t tu_adds;
    uint64_t ir_emits;
    uint64_t optimizes;
    uint64_t codegens;
    uint64_t rejected_dup_tu;
    uint64_t rejected_no_tu;
    uint64_t rejected_no_ir;
    uint64_t rejected_not_optimized;
    uint64_t rejected_full;
}amni_llvm_ctx_t;
void amni_llvm_init(amni_llvm_ctx_t* ctx);
int amni_llvm_add_tu(amni_llvm_ctx_t* ctx, const char* name);
uint32_t amni_llvm_emit_ir(amni_llvm_ctx_t* ctx, const char* tu);
int amni_llvm_optimize(amni_llvm_ctx_t* ctx, uint32_t ir_id);
uint32_t amni_llvm_codegen(amni_llvm_ctx_t* ctx, uint32_t ir_id);
#endif
