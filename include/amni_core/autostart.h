#ifndef AMNI_CORE_AUTOSTART_H
#define AMNI_CORE_AUTOSTART_H
#include <stdint.h>
#define AMNI_AUTOSTART_MAX 16u
#define AMNI_AUTOSTART_NAME_MAX 32u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_AUTOSTART_NAME_MAX];
    uint32_t app_id;
    uint32_t enabled;
    uint32_t run_once;
    uint32_t did_run;
    uint64_t delay_ms;
}amni_autostart_entry_t;
typedef struct{
    amni_autostart_entry_t entries[AMNI_AUTOSTART_MAX];
    uint32_t next_id;
    uint64_t now_ms;
    uint64_t session_start_ms;
    uint64_t fires;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_autostart_ctx_t;
void amni_autostart_init(amni_autostart_ctx_t* ctx);
void amni_autostart_advance(amni_autostart_ctx_t* ctx, uint64_t delta_ms);
void amni_autostart_session_start(amni_autostart_ctx_t* ctx);
uint32_t amni_autostart_add(amni_autostart_ctx_t* ctx, const char* name, uint32_t app_id, uint64_t delay_ms, int run_once);
amni_autostart_entry_t* amni_autostart_find(amni_autostart_ctx_t* ctx, uint32_t id);
int amni_autostart_set_enabled(amni_autostart_ctx_t* ctx, uint32_t id, int enabled);
uint32_t amni_autostart_tick(amni_autostart_ctx_t* ctx);
#endif
