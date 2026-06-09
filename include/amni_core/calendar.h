#ifndef AMNI_CORE_CALENDAR_H
#define AMNI_CORE_CALENDAR_H
#include <stdint.h>
#define AMNI_CAL_EVENTS_MAX 64u
#define AMNI_CAL_TITLE_MAX 64u
#define AMNI_CAL_RRULE_NONE 0u
#define AMNI_CAL_RRULE_DAILY 1u
#define AMNI_CAL_RRULE_WEEKLY 2u
#define AMNI_CAL_RRULE_MONTHLY 3u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char title[AMNI_CAL_TITLE_MAX];
    uint64_t start_ms;
    uint64_t end_ms;
    uint32_t rrule;
    uint32_t recur_count;
}amni_cal_event_t;
typedef struct{
    amni_cal_event_t events[AMNI_CAL_EVENTS_MAX];
    uint32_t next_id;
    uint64_t adds;
    uint64_t removes;
    uint64_t rejected_full;
    uint64_t rejected_bad_range;
    uint64_t rejected_bad_rrule;
}amni_cal_ctx_t;
void amni_cal_init(amni_cal_ctx_t* ctx);
uint32_t amni_cal_add(amni_cal_ctx_t* ctx, const char* title, uint64_t start_ms, uint64_t end_ms, uint32_t rrule);
amni_cal_event_t* amni_cal_find(amni_cal_ctx_t* ctx, uint32_t id);
int amni_cal_remove(amni_cal_ctx_t* ctx, uint32_t id);
uint32_t amni_cal_query_range(const amni_cal_ctx_t* ctx, uint64_t from_ms, uint64_t to_ms, uint32_t* out_ids, uint32_t out_max);
int amni_cal_occurs_at(const amni_cal_event_t* e, uint64_t at_ms);
#endif
