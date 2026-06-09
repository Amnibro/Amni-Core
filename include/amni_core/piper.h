#ifndef AMNI_CORE_PIPER_H
#define AMNI_CORE_PIPER_H
#include <stdint.h>
#define AMNI_PIPER_MAX 16
#define AMNI_PIPER_DEV_MAX 16
#define AMNI_PIPER_ACTION_MAX 48
#define AMNI_PIPER_BTN_MAX 32
typedef struct{
    uint32_t in_use;
    char device[AMNI_PIPER_DEV_MAX];
    uint32_t button;
    char action[AMNI_PIPER_ACTION_MAX];
    uint64_t fires;
}amni_piper_bind_t;
typedef struct{
    amni_piper_bind_t binds[AMNI_PIPER_MAX];
    uint64_t adds;
    uint64_t removes;
    uint64_t fires_total;
    uint64_t rejected_dup_button;
    uint64_t rejected_bad_button;
    uint64_t rejected_empty_action;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_piper_ctx_t;
void amni_piper_init(amni_piper_ctx_t* ctx);
int amni_piper_bind(amni_piper_ctx_t* ctx, const char* device, uint32_t button, const char* action);
int amni_piper_unbind(amni_piper_ctx_t* ctx, const char* device, uint32_t button);
int amni_piper_fire(amni_piper_ctx_t* ctx, const char* device, uint32_t button);
uint32_t amni_piper_count(const amni_piper_ctx_t* ctx);
#endif
