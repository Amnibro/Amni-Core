#ifndef AMNI_CORE_MACHINED_H
#define AMNI_CORE_MACHINED_H
#include <stdint.h>
#define AMNI_MACHINED_MAX 4u
#define AMNI_MACHINED_NAME_MAX 32u
#define AMNI_MACHINED_SERVICE_MAX 32u
#define AMNI_MACHINED_CLASS_HOST      0u
#define AMNI_MACHINED_CLASS_CONTAINER 1u
#define AMNI_MACHINED_CLASS_VM        2u
typedef struct{
    uint32_t in_use;
    uint32_t class;
    uint32_t leader_pid;
    char name[AMNI_MACHINED_NAME_MAX];
    char service[AMNI_MACHINED_SERVICE_MAX];
}amni_machined_entry_t;
typedef struct{
    amni_machined_entry_t machines[AMNI_MACHINED_MAX];
    uint64_t registers;
    uint64_t terminates;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_class;
}amni_machined_ctx_t;
void amni_machined_init(amni_machined_ctx_t* ctx);
int amni_machined_register(amni_machined_ctx_t* ctx, const char* name, uint32_t class, uint32_t leader_pid, const char* service);
int amni_machined_terminate(amni_machined_ctx_t* ctx, const char* name);
uint32_t amni_machined_count(const amni_machined_ctx_t* ctx);
uint32_t amni_machined_count_by_class(const amni_machined_ctx_t* ctx, uint32_t class);
#endif
