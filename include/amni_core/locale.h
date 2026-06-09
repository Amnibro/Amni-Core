#ifndef AMNI_CORE_LOCALE_H
#define AMNI_CORE_LOCALE_H
#include <stdint.h>
#define AMNI_LOCALE_MAX 16u
#define AMNI_LOCALE_TAG_MAX 16u
#define AMNI_LOCALE_NAME_MAX 32u
#define AMNI_LOCALE_BUF_MAX 64u
#define AMNI_LOCALE_DATE_YMD 1u
#define AMNI_LOCALE_DATE_DMY 2u
#define AMNI_LOCALE_DATE_MDY 3u
typedef struct{
    char tag[AMNI_LOCALE_TAG_MAX];
    char name[AMNI_LOCALE_NAME_MAX];
    char decimal_sep;
    char thousand_sep;
    char date_sep;
    uint32_t date_order;
    uint32_t time_24h;
    uint32_t first_day_of_week;
    char currency[8];
    char language[8];
    char region[8];
}amni_locale_t;
typedef struct{
    amni_locale_t locales[AMNI_LOCALE_MAX];
    uint32_t locale_count;
    uint32_t active_index;
    uint64_t format_calls;
    uint64_t parse_fails;
}amni_locale_ctx_t;
typedef struct{uint32_t y;uint32_t m;uint32_t d;uint32_t hh;uint32_t mm;uint32_t ss;}amni_locale_dt_t;
void amni_locale_ctx_init(amni_locale_ctx_t* ctx);
int amni_locale_register(amni_locale_ctx_t* ctx, const amni_locale_t* loc);
int amni_locale_set_active(amni_locale_ctx_t* ctx, const char* tag);
const amni_locale_t* amni_locale_active(const amni_locale_ctx_t* ctx);
const amni_locale_t* amni_locale_find(const amni_locale_ctx_t* ctx, const char* tag);
uint32_t amni_locale_format_int(amni_locale_ctx_t* ctx, int64_t value, char* out, uint32_t out_size);
uint32_t amni_locale_format_decimal(amni_locale_ctx_t* ctx, int64_t whole, uint32_t frac, uint32_t frac_digits, char* out, uint32_t out_size);
uint32_t amni_locale_format_date(amni_locale_ctx_t* ctx, const amni_locale_dt_t* dt, char* out, uint32_t out_size);
uint32_t amni_locale_format_time(amni_locale_ctx_t* ctx, const amni_locale_dt_t* dt, char* out, uint32_t out_size);
void amni_locale_install_defaults(amni_locale_ctx_t* ctx);
#endif
