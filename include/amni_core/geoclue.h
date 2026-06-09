#ifndef AMNI_CORE_GEOCLUE_H
#define AMNI_CORE_GEOCLUE_H
#include <stdint.h>
#define AMNI_GC_MAX 8
#define AMNI_GC_DESKTOP_MAX 32
#define AMNI_GC_PROV_NETWORK 0u
#define AMNI_GC_PROV_GPS     1u
#define AMNI_GC_PROV_WIFI    2u
#define AMNI_GC_PROV_IP      3u
#define AMNI_GC_ACC_COUNTRY  0u
#define AMNI_GC_ACC_CITY     1u
#define AMNI_GC_ACC_STREET   2u
#define AMNI_GC_ACC_EXACT    3u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char desktop[AMNI_GC_DESKTOP_MAX];
    uint32_t accuracy;
    uint32_t active_provider;
    int32_t lat_e7;
    int32_t lon_e7;
    uint32_t has_fix;
}amni_gc_client_t;
typedef struct{
    amni_gc_client_t clients[AMNI_GC_MAX];
    uint32_t next_id;
    uint64_t creates;
    uint64_t fixes;
    uint64_t releases;
    uint64_t rejected_bad_provider;
    uint64_t rejected_bad_accuracy;
    uint64_t rejected_no_client;
    uint64_t rejected_full;
}amni_gc_ctx_t;
void amni_gc_init(amni_gc_ctx_t* ctx);
uint32_t amni_gc_create(amni_gc_ctx_t* ctx, const char* desktop, uint32_t accuracy);
int amni_gc_set_provider(amni_gc_ctx_t* ctx, uint32_t id, uint32_t provider);
int amni_gc_update_fix(amni_gc_ctx_t* ctx, uint32_t id, int32_t lat_e7, int32_t lon_e7);
int amni_gc_release(amni_gc_ctx_t* ctx, uint32_t id);
uint32_t amni_gc_active(const amni_gc_ctx_t* ctx);
#endif
