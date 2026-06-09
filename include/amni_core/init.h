#ifndef AMNI_CORE_INIT_H
#define AMNI_CORE_INIT_H
#include <stdint.h>
#define AMNI_INIT_MAX_SERVICES 64u
#define AMNI_INIT_MAX_DEPS 8u
#define AMNI_INIT_NAME_MAX 32u
#define AMNI_INIT_RESPAWN_WINDOW_MS 60000u
#define AMNI_INIT_RESPAWN_MAX 5u
#define AMNI_INIT_KIND_ONESHOT 1u
#define AMNI_INIT_KIND_GUARDIAN  2u
#define AMNI_INIT_STATE_INACTIVE 0u
#define AMNI_INIT_STATE_STARTING 1u
#define AMNI_INIT_STATE_RUNNING  2u
#define AMNI_INIT_STATE_STOPPING 3u
#define AMNI_INIT_STATE_FAILED   4u
#define AMNI_INIT_STATE_FINISHED 5u
typedef int(*amni_init_fn)(void* arg);
typedef struct{
    uint32_t id;
    uint32_t in_use;
    uint32_t kind;
    uint32_t state;
    char name[AMNI_INIT_NAME_MAX];
    amni_init_fn start;
    amni_init_fn stop;
    void* arg;
    uint32_t deps[AMNI_INIT_MAX_DEPS];
    uint32_t dep_count;
    uint64_t starts;
    uint64_t restarts;
    uint64_t failures;
    uint64_t last_start_ms;
    uint64_t respawn_window_start_ms;
    uint32_t respawn_count;
    int last_exit;
}amni_init_service_t;
typedef struct{
    amni_init_service_t svcs[AMNI_INIT_MAX_SERVICES];
    uint32_t svc_count;
    uint32_t next_id;
    uint64_t now_ms;
    uint64_t starts_total;
    uint64_t failures_total;
}amni_init_ctx_t;
void amni_init_init(amni_init_ctx_t* ctx);
uint32_t amni_init_register(amni_init_ctx_t* ctx, const char* name, uint32_t kind, amni_init_fn start, amni_init_fn stop, void* arg);
int amni_init_add_dep(amni_init_ctx_t* ctx, uint32_t svc_id, uint32_t dep_id);
int amni_init_start(amni_init_ctx_t* ctx, uint32_t svc_id);
int amni_init_stop(amni_init_ctx_t* ctx, uint32_t svc_id);
int amni_init_restart(amni_init_ctx_t* ctx, uint32_t svc_id);
int amni_init_handle_exit(amni_init_ctx_t* ctx, uint32_t svc_id, int exit_code);
void amni_init_advance(amni_init_ctx_t* ctx, uint64_t delta_ms);
amni_init_service_t* amni_init_find(amni_init_ctx_t* ctx, uint32_t svc_id);
amni_init_service_t* amni_init_find_name(amni_init_ctx_t* ctx, const char* name);
uint32_t amni_init_state(amni_init_ctx_t* ctx, uint32_t svc_id);
#endif
