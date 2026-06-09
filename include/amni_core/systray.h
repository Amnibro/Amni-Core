#ifndef AMNI_CORE_SYSTRAY_H
#define AMNI_CORE_SYSTRAY_H
#include <stdint.h>
#define AMNI_SYSTRAY_MAX 8u
#define AMNI_SYSTRAY_NAME_MAX 32u
#define AMNI_SYSTRAY_TIP_MAX 64u
#define AMNI_SYSTRAY_STATUS_PASSIVE 0u
#define AMNI_SYSTRAY_STATUS_ACTIVE 1u
#define AMNI_SYSTRAY_STATUS_ATTENTION 2u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char app[AMNI_SYSTRAY_NAME_MAX];
    char tooltip[AMNI_SYSTRAY_TIP_MAX];
    uint32_t status;
    uint32_t app_id;
}amni_systray_item_t;
typedef struct{
    amni_systray_item_t items[AMNI_SYSTRAY_MAX];
    uint32_t next_id;
    uint64_t adds;
    uint64_t removes;
    uint64_t rejected_full;
    uint64_t rejected_dup;
}amni_systray_ctx_t;
void amni_systray_init(amni_systray_ctx_t* ctx);
uint32_t amni_systray_add(amni_systray_ctx_t* ctx, const char* app, uint32_t app_id, const char* tooltip);
amni_systray_item_t* amni_systray_find(amni_systray_ctx_t* ctx, uint32_t id);
int amni_systray_set_status(amni_systray_ctx_t* ctx, uint32_t id, uint32_t status);
int amni_systray_set_tooltip(amni_systray_ctx_t* ctx, uint32_t id, const char* tooltip);
int amni_systray_remove(amni_systray_ctx_t* ctx, uint32_t id);
uint32_t amni_systray_count(const amni_systray_ctx_t* ctx);
#endif
