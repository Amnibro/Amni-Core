#ifndef AMNI_CORE_SMARTD_H
#define AMNI_CORE_SMARTD_H
#include <stdint.h>
#define AMNI_SMARTD_MAX 8u
#define AMNI_SMARTD_DEV_MAX 24u
#define AMNI_SMARTD_HEALTH_HEALTHY 0u
#define AMNI_SMARTD_HEALTH_WARNING 1u
#define AMNI_SMARTD_HEALTH_FAILING 2u
#define AMNI_SMARTD_WARN_REALLOC 8u
#define AMNI_SMARTD_FAIL_REALLOC 32u
#define AMNI_SMARTD_WARN_TEMP_C 55u
#define AMNI_SMARTD_FAIL_TEMP_C 70u
typedef struct{
    uint32_t in_use;
    uint32_t reallocated_sectors;
    uint32_t temp_c;
    uint32_t last_health;
    char dev[AMNI_SMARTD_DEV_MAX];
}amni_smartd_drive_t;
typedef struct{
    amni_smartd_drive_t drives[AMNI_SMARTD_MAX];
    uint64_t registers;
    uint64_t checks;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t warnings;
    uint64_t failings;
}amni_smartd_ctx_t;
void amni_smartd_init(amni_smartd_ctx_t* ctx);
int amni_smartd_register(amni_smartd_ctx_t* ctx, const char* dev);
int amni_smartd_update(amni_smartd_ctx_t* ctx, const char* dev, uint32_t reallocated, uint32_t temp_c);
uint32_t amni_smartd_check(amni_smartd_ctx_t* ctx, const char* dev);
uint32_t amni_smartd_count(const amni_smartd_ctx_t* ctx);
#endif
