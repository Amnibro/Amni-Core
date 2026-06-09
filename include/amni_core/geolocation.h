#ifndef AMNI_CORE_GEOLOCATION_H
#define AMNI_CORE_GEOLOCATION_H
#include <stdint.h>
typedef struct{
    uint32_t has_fix;
    int32_t lat_millideg;
    int32_t lon_millideg;
    uint32_t accuracy_m;
    uint64_t last_update_ms;
    uint64_t now_ms;
    uint64_t updates;
    uint64_t rejected_bad_lat;
    uint64_t rejected_bad_lon;
    uint64_t rejected_bad_accuracy;
}amni_geo_ctx_t;
void amni_geo_init(amni_geo_ctx_t* ctx);
void amni_geo_advance(amni_geo_ctx_t* ctx, uint64_t delta_ms);
int amni_geo_update(amni_geo_ctx_t* ctx, int32_t lat_millideg, int32_t lon_millideg, uint32_t accuracy_m);
int amni_geo_clear(amni_geo_ctx_t* ctx);
int amni_geo_is_daytime(const amni_geo_ctx_t* ctx, uint32_t hour_utc);
#endif
