#ifndef AMNI_CORE_TIMERS_H
#define AMNI_CORE_TIMERS_H
#include <stdint.h>
#define AMNI_TIMERS_MAX 32u
#define AMNI_TIMERS_NAME_MAX 32u
#define AMNI_TIMERS_KIND_INTERVAL 0u
#define AMNI_TIMERS_KIND_CALENDAR 1u
#define AMNI_TIMERS_WILDCARD 0xFFu
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_TIMERS_NAME_MAX];
    uint32_t kind;
    uint32_t enabled;
    uint64_t interval_ms;
    uint64_t next_fire_ms;
    uint8_t cal_minute;
    uint8_t cal_hour;
    uint8_t cal_dow;
    uint64_t fires;
}amni_stimer_t;
typedef struct{
    amni_stimer_t timers[AMNI_TIMERS_MAX];
    uint32_t next_id;
    uint64_t now_ms;
    uint64_t total_fires;
    uint64_t rejected_full;
    uint64_t rejected_disabled;
}amni_timers_ctx_t;
void amni_timers_init(amni_timers_ctx_t* ctx);
void amni_timers_advance(amni_timers_ctx_t* ctx, uint64_t delta_ms);
uint32_t amni_timers_add_interval(amni_timers_ctx_t* ctx, const char* name, uint64_t interval_ms);
uint32_t amni_timers_add_calendar(amni_timers_ctx_t* ctx, const char* name, uint8_t minute, uint8_t hour, uint8_t dow);
amni_stimer_t* amni_timers_find(amni_timers_ctx_t* ctx, uint32_t id);
int amni_timers_set_enabled(amni_timers_ctx_t* ctx, uint32_t id, int enabled);
uint32_t amni_timers_tick(amni_timers_ctx_t* ctx, uint8_t minute, uint8_t hour, uint8_t dow);
#endif
