#ifndef AMNI_CORE_DOTNET_RT_H
#define AMNI_CORE_DOTNET_RT_H
#include <stdint.h>
#define AMNI_DNRT_ASM_MAX 16
#define AMNI_DNRT_DOMAIN_MAX 16
#define AMNI_DNRT_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_DNRT_NAME_MAX];
}amni_dnrt_asm_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t asm_idx;
    uint64_t invokes;
}amni_dnrt_domain_t;
typedef struct{
    amni_dnrt_asm_t asms[AMNI_DNRT_ASM_MAX];
    amni_dnrt_domain_t domains[AMNI_DNRT_DOMAIN_MAX];
    uint32_t next_id;
    uint64_t asm_loads;
    uint64_t domain_creates;
    uint64_t invokes;
    uint64_t domain_unloads;
    uint64_t rejected_dup_asm;
    uint64_t rejected_no_asm;
    uint64_t rejected_unknown;
    uint64_t rejected_full;
}amni_dnrt_ctx_t;
void amni_dnrt_init(amni_dnrt_ctx_t* ctx);
int amni_dnrt_load_asm(amni_dnrt_ctx_t* ctx, const char* name);
uint32_t amni_dnrt_create_domain(amni_dnrt_ctx_t* ctx, const char* asm_name);
int amni_dnrt_invoke(amni_dnrt_ctx_t* ctx, uint32_t domain_id);
int amni_dnrt_unload_domain(amni_dnrt_ctx_t* ctx, uint32_t domain_id);
#endif
