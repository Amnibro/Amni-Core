#ifndef AMNI_CORE_TIMEZONE_H
#define AMNI_CORE_TIMEZONE_H
#include <stdint.h>
#define AMNI_TZ_MAX 8u
#define AMNI_TZ_NAME_MAX 32u
#define AMNI_TZ_ABBR_MAX 8u
#define AMNI_TZ_UTC       0u
#define AMNI_TZ_NEW_YORK  1u
#define AMNI_TZ_CHICAGO   2u
#define AMNI_TZ_DENVER    3u
#define AMNI_TZ_LA        4u
#define AMNI_TZ_LONDON    5u
#define AMNI_TZ_BERLIN    6u
#define AMNI_TZ_TOKYO     7u
typedef struct{
    uint32_t year;
    uint32_t month;
    uint32_t day;
    uint32_t hour;
    uint32_t minute;
    uint32_t second;
    uint32_t weekday;
}amni_tz_datetime_t;
typedef struct{
    char name[AMNI_TZ_NAME_MAX];
    char std_abbr[AMNI_TZ_ABBR_MAX];
    char dst_abbr[AMNI_TZ_ABBR_MAX];
    int32_t std_offset_min;
    int32_t dst_offset_min;
    uint32_t observes_dst;
    uint32_t dst_start_month;
    uint32_t dst_start_week;
    uint32_t dst_start_dow;
    uint32_t dst_end_month;
    uint32_t dst_end_week;
    uint32_t dst_end_dow;
    uint32_t in_use;
}amni_tz_t;
typedef struct{
    amni_tz_t zones[AMNI_TZ_MAX];
    uint32_t count;
    uint32_t active;
    uint64_t lookups;
    uint64_t dst_active_queries;
}amni_tz_ctx_t;
void amni_tz_init(amni_tz_ctx_t* ctx);
const amni_tz_t* amni_tz_get(amni_tz_ctx_t* ctx, uint32_t id);
uint32_t amni_tz_find_by_name(amni_tz_ctx_t* ctx, const char* name);
int amni_tz_set_active(amni_tz_ctx_t* ctx, uint32_t id);
int amni_tz_is_dst(amni_tz_ctx_t* ctx, uint32_t id, const amni_tz_datetime_t* utc);
int32_t amni_tz_offset_min(amni_tz_ctx_t* ctx, uint32_t id, const amni_tz_datetime_t* utc);
void amni_tz_convert(amni_tz_ctx_t* ctx, uint32_t id, const amni_tz_datetime_t* utc, amni_tz_datetime_t* local, const char** abbr_out);
int amni_tz_is_leap(uint32_t year);
uint32_t amni_tz_days_in_month(uint32_t year, uint32_t month);
#endif
