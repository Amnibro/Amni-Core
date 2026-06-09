#include <string.h>
#include "amni_core/llvm_tc.h"
static void amni_llvm_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_llvm_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_llvm_init(amni_llvm_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_llvm_find_tu(const amni_llvm_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_LLVM_TU_MAX;i++)if(ctx->tus[i].in_use&&amni_llvm_eq(ctx->tus[i].name,name))return (int)i;
    return -1;
}
static amni_llvm_ir_t* amni_llvm_find_ir(amni_llvm_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_LLVM_IR_MAX;i++)if(ctx->irs[i].in_use&&ctx->irs[i].id==id)return &ctx->irs[i];
    return 0;
}
int amni_llvm_add_tu(amni_llvm_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_llvm_find_tu(ctx,name)>=0){ctx->rejected_dup_tu++;return 0;}
    for(uint32_t i=0;i<AMNI_LLVM_TU_MAX;i++){
        if(!ctx->tus[i].in_use){
            ctx->tus[i].in_use=1u;
            amni_llvm_cpy(ctx->tus[i].name,name,AMNI_LLVM_NAME_MAX);
            ctx->tu_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_llvm_emit_ir(amni_llvm_ctx_t* ctx, const char* tu){
    if(!ctx||!tu)return 0u;
    int ti=amni_llvm_find_tu(ctx,tu);
    if(ti<0){ctx->rejected_no_tu++;return 0u;}
    for(uint32_t i=0;i<AMNI_LLVM_IR_MAX;i++){
        if(!ctx->irs[i].in_use){
            ctx->irs[i].in_use=1u;ctx->irs[i].id=ctx->next_id++;ctx->irs[i].tu_idx=(uint32_t)ti;
            ctx->ir_emits++;
            return ctx->irs[i].id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_llvm_optimize(amni_llvm_ctx_t* ctx, uint32_t ir_id){
    if(!ctx||ir_id==0u)return 0;
    amni_llvm_ir_t* ir=amni_llvm_find_ir(ctx,ir_id);
    if(!ir){ctx->rejected_no_ir++;return 0;}
    ir->optimized=1u;ctx->optimizes++;return 1;
}
uint32_t amni_llvm_codegen(amni_llvm_ctx_t* ctx, uint32_t ir_id){
    if(!ctx||ir_id==0u)return 0u;
    amni_llvm_ir_t* ir=amni_llvm_find_ir(ctx,ir_id);
    if(!ir){ctx->rejected_no_ir++;return 0u;}
    if(!ir->optimized){ctx->rejected_not_optimized++;return 0u;}
    for(uint32_t i=0;i<AMNI_LLVM_OBJ_MAX;i++){
        if(!ctx->objs[i].in_use){
            ctx->objs[i].in_use=1u;ctx->objs[i].id=ctx->next_id++;ctx->objs[i].ir_idx=(uint32_t)(ir-ctx->irs);
            ctx->codegens++;
            return ctx->objs[i].id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
