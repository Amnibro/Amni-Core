#ifndef AMNI_CORE_THERMALD_H
#define AMNI_CORE_THERMALD_H
#include <stdint.h>
#define AMNI_THERMALD_MAX 8u
#define AMNI_THERMALD_NAME_MAX 24u
#define AMNI_THERMALD_COOL_NONE     0u
#define AMNI_THERMALD_COOL_PASSIVE  1u
#define AMNI_THERMALD_COOL_ACTIVE   2u
#define AMNI_THERMALD_COOL_SHUTDOWN 3u
typedef struct{
    uint32_t in_use;
    uint32_t temp_c;
    uint32_t trip_passive;
    uint32_t trip_active;
    uint32_t trip_shutdown;
    uint32_t cooling;
    char name[AMNI_THERMALD_NAME_MAX];
}amni_thermald_zone_t;
typedef struct{
    amni_thermald_zone_t zones[AMNI_THERMALD_MAX];
    uint64_t registers;
    uint64_t updates;
    uint64_t passive_events;
    uint64_t active_events;
    uint64_t shutdown_events;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_trips;
}amni_thermald_ctx_t;
void amni_thermald_init(amni_thermald_ctx_t* ctx);
int amni_thermald_register(amni_thermald_ctx_t* ctx, const char* name, uint32_t trip_passive, uint32_t trip_active, uint32_t trip_shutdown);
uint32_t amni_thermald_update(amni_thermald_ctx_t* ctx, const char* name, uint32_t temp_c);
uint32_t amni_thermald_zone_cooling(const amni_thermald_ctx_t* ctx, const char* name);
uint32_t amni_thermald_count(const amni_thermald_ctx_t* ctx);
#endif
