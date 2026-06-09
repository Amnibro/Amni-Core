#ifndef AMNI_CORE_PROMETHEUS_H
#define AMNI_CORE_PROMETHEUS_H
#include <stdint.h>
#define AMNI_PROM_TARGET_MAX 8
#define AMNI_PROM_SERIES_MAX 32
#define AMNI_PROM_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char endpoint[AMNI_PROM_NAME_MAX];
    uint32_t up;
    uint64_t scrapes;
}amni_prom_target_t;
typedef struct{
    uint32_t in_use;
    uint32_t target_idx;
    char metric[AMNI_PROM_NAME_MAX];
    double value;
    uint64_t samples;
}amni_prom_series_t;
typedef struct{
    amni_prom_target_t targets[AMNI_PROM_TARGET_MAX];
    amni_prom_series_t series[AMNI_PROM_SERIES_MAX];
    uint64_t target_adds;
    uint64_t scrapes_total;
    uint64_t series_writes;
    uint64_t rejected_dup_target;
    uint64_t rejected_no_target;
    uint64_t rejected_target_down;
    uint64_t rejected_empty_metric;
    uint64_t rejected_full;
}amni_prom_ctx_t;
void amni_prom_init(amni_prom_ctx_t* ctx);
int amni_prom_add_target(amni_prom_ctx_t* ctx, const char* endpoint);
int amni_prom_set_up(amni_prom_ctx_t* ctx, const char* endpoint, uint32_t up);
int amni_prom_scrape(amni_prom_ctx_t* ctx, const char* endpoint, const char* metric, double value);
int amni_prom_query(amni_prom_ctx_t* ctx, const char* endpoint, const char* metric, double* out);
#endif
