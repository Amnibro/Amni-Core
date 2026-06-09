#ifndef AMNI_CORE_SERVICE_H
#define AMNI_CORE_SERVICE_H
#include <stdint.h>
#define AMNI_SERVICE_MAX 32u
#define AMNI_SERVICE_NAME_MAX 32u
#define AMNI_SERVICE_DEPS_MAX 10u
#define AMNI_SERVICE_RESTART_NEVER 0u
#define AMNI_SERVICE_RESTART_ON_FAILURE 1u
#define AMNI_SERVICE_RESTART_ALWAYS 2u
#define AMNI_SERVICE_STATE_STOPPED 0u
#define AMNI_SERVICE_STATE_STARTING 1u
#define AMNI_SERVICE_STATE_RUNNING 2u
#define AMNI_SERVICE_STATE_BACKOFF 3u
#define AMNI_SERVICE_STATE_FAILED_HARD 4u
#define AMNI_SERVICE_BACKOFF_BASE_MS 500u
#define AMNI_SERVICE_BACKOFF_CAP_MS 60000u
#define AMNI_SERVICE_BURST_WINDOW_MS 60000u
#define AMNI_SERVICE_BURST_MAX 10u
typedef struct{
    uint32_t id;
    uint32_t in_use;
    char name[AMNI_SERVICE_NAME_MAX];
    uint32_t restart_policy;
    uint32_t state;
    uint32_t fail_count;
    uint32_t burst_count;
    uint64_t burst_window_start_ms;
    uint64_t next_start_at_ms;
    uint32_t deps[AMNI_SERVICE_DEPS_MAX];
    uint32_t dep_count;
    uint64_t starts;
    uint64_t failures;
}amni_service_t;
typedef struct{
    amni_service_t svcs[AMNI_SERVICE_MAX];
    uint32_t next_id;
    uint64_t now_ms;
    uint64_t total_restarts;
    uint64_t hard_failures;
}amni_service_ctx_t;
void amni_service_init(amni_service_ctx_t* ctx);
uint32_t amni_service_register(amni_service_ctx_t* ctx, const char* name, uint32_t restart_policy);
int amni_service_add_dep(amni_service_ctx_t* ctx, uint32_t id, uint32_t dep_id);
int amni_service_start(amni_service_ctx_t* ctx, uint32_t id);
int amni_service_report_exit(amni_service_ctx_t* ctx, uint32_t id, uint32_t success);
amni_service_t* amni_service_find(amni_service_ctx_t* ctx, uint32_t id);
void amni_service_tick(amni_service_ctx_t* ctx);
void amni_service_advance(amni_service_ctx_t* ctx, uint64_t delta_ms);
#endif
