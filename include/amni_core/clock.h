#ifndef AMNI_CORE_CLOCK_H
#define AMNI_CORE_CLOCK_H
#include <stdint.h>
#define AMNI_CLOCK_MAX_TIMERS 32u
typedef struct{
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint32_t nanosecond;
}amni_datetime_t;
typedef void(*amni_timer_cb_t)(void* ctx);
typedef struct{
    uint32_t id;
    uint64_t fire_at_ms;
    uint64_t period_ms;
    amni_timer_cb_t cb;
    void* ctx;
    uint8_t active;
}amni_timer_t;
typedef struct{
    amni_timer_t timers[AMNI_CLOCK_MAX_TIMERS];
    uint32_t next_id;
    uint64_t boot_ms;
    uint64_t now_ms;
}amni_clock_ctx_t;
void amni_clock_init(amni_clock_ctx_t* ctx, uint64_t boot_ms);
void amni_clock_advance(amni_clock_ctx_t* ctx, uint64_t delta_ms);
uint64_t amni_clock_now_ms(const amni_clock_ctx_t* ctx);
uint64_t amni_clock_uptime_ms(const amni_clock_ctx_t* ctx);
uint32_t amni_clock_timer_once(amni_clock_ctx_t* ctx, uint64_t delay_ms, amni_timer_cb_t cb, void* cb_ctx);
uint32_t amni_clock_timer_periodic(amni_clock_ctx_t* ctx, uint64_t period_ms, amni_timer_cb_t cb, void* cb_ctx);
int amni_clock_timer_cancel(amni_clock_ctx_t* ctx, uint32_t id);
int amni_clock_tick(amni_clock_ctx_t* ctx);
uint64_t amni_datetime_to_epoch_ms(const amni_datetime_t* dt);
#endif
