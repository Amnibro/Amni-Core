#ifndef AMNI_CORE_SUSPEND_H
#define AMNI_CORE_SUSPEND_H
#include <stdint.h>
#define AMNI_SUSPEND_S0 0u
#define AMNI_SUSPEND_S1 1u
#define AMNI_SUSPEND_S3 3u
#define AMNI_SUSPEND_S4 4u
#define AMNI_SUSPEND_WAKE_RTC 0u
#define AMNI_SUSPEND_WAKE_KEYBOARD 1u
#define AMNI_SUSPEND_WAKE_LID 2u
#define AMNI_SUSPEND_WAKE_NET 3u
#define AMNI_SUSPEND_WAKE_POWER_BUTTON 4u
#define AMNI_SUSPEND_WAKE_USB 5u
#define AMNI_SUSPEND_WAKE_MAX 8u
#define AMNI_SUSPEND_QUIESCE_MAX 16u
typedef void(*amni_quiesce_fn)(void* ctx);
typedef struct{
    amni_quiesce_fn fn;
    void* ctx;
    uint32_t in_use;
    uint64_t calls;
}amni_quiesce_cb_t;
typedef struct{
    uint32_t state;
    uint32_t target_state;
    uint32_t wake_mask;
    amni_quiesce_cb_t quiesces[AMNI_SUSPEND_QUIESCE_MAX];
    uint64_t enter_count[5];
    uint64_t wake_count[AMNI_SUSPEND_WAKE_MAX];
    uint64_t rejected_bad_state;
    uint64_t rejected_masked_wake;
    uint64_t now_ms;
    uint64_t last_suspend_ms;
    uint64_t total_suspended_ms;
}amni_suspend_ctx_t;
void amni_suspend_init(amni_suspend_ctx_t* ctx);
int amni_suspend_register_quiesce(amni_suspend_ctx_t* ctx, amni_quiesce_fn fn, void* cb_ctx);
int amni_suspend_set_wake_source(amni_suspend_ctx_t* ctx, uint32_t source, uint32_t enabled);
int amni_suspend_is_wake_enabled(const amni_suspend_ctx_t* ctx, uint32_t source);
int amni_suspend_enter(amni_suspend_ctx_t* ctx, uint32_t target);
int amni_suspend_wake(amni_suspend_ctx_t* ctx, uint32_t source);
uint32_t amni_suspend_state(const amni_suspend_ctx_t* ctx);
void amni_suspend_advance(amni_suspend_ctx_t* ctx, uint64_t delta_ms);
#endif
