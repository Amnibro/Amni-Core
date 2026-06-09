#ifndef AMNI_CORE_CRON_H
#define AMNI_CORE_CRON_H
#include <stdint.h>
#define AMNI_CRON_JOBS_MAX 64u
#define AMNI_CRON_NAME_MAX 48u
#define AMNI_CRON_WILDCARD 0xFFu
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_CRON_NAME_MAX];
    uint8_t minute;
    uint8_t hour;
    uint8_t day_of_month;
    uint8_t month;
    uint8_t day_of_week;
    uint64_t last_run_ms;
    uint64_t run_count;
}amni_cron_job_t;
typedef struct{
    amni_cron_job_t jobs[AMNI_CRON_JOBS_MAX];
    uint32_t next_id;
    uint64_t now_ms;
    uint32_t now_minute;
    uint32_t now_hour;
    uint32_t now_dom;
    uint32_t now_month;
    uint32_t now_dow;
    uint64_t fires;
    uint64_t rejected_field;
    uint64_t rejected_full;
}amni_cron_ctx_t;
void amni_cron_init(amni_cron_ctx_t* ctx);
uint32_t amni_cron_add(amni_cron_ctx_t* ctx, const char* name, uint8_t minute, uint8_t hour, uint8_t dom, uint8_t month, uint8_t dow);
int amni_cron_remove(amni_cron_ctx_t* ctx, uint32_t id);
void amni_cron_set_time(amni_cron_ctx_t* ctx, uint32_t minute, uint32_t hour, uint32_t dom, uint32_t month, uint32_t dow);
uint32_t amni_cron_tick(amni_cron_ctx_t* ctx);
uint32_t amni_cron_job_count(const amni_cron_ctx_t* ctx);
#endif
