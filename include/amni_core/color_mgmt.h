#ifndef AMNI_CORE_COLOR_MGMT_H
#define AMNI_CORE_COLOR_MGMT_H
#include <stdint.h>
#define AMNI_CM_PROFILES_MAX 16u
#define AMNI_CM_DISPLAYS_MAX 8u
#define AMNI_CM_NAME_MAX 48u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_CM_NAME_MAX];
    int32_t gamma_mcd;
    int32_t brightness_mcd;
    int32_t contrast_mcd;
}amni_cm_profile_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t active_profile_id;
}amni_cm_display_t;
typedef struct{
    amni_cm_profile_t profiles[AMNI_CM_PROFILES_MAX];
    amni_cm_display_t displays[AMNI_CM_DISPLAYS_MAX];
    uint32_t next_profile_id;
    uint32_t next_display_id;
    uint64_t rejected_unknown;
    uint64_t rejected_gamma_range;
    uint64_t applies;
}amni_cm_ctx_t;
void amni_cm_init(amni_cm_ctx_t* ctx);
uint32_t amni_cm_register_profile(amni_cm_ctx_t* ctx, const char* name, int32_t gamma_mcd, int32_t brightness_mcd, int32_t contrast_mcd);
uint32_t amni_cm_register_display(amni_cm_ctx_t* ctx);
int amni_cm_set_profile(amni_cm_ctx_t* ctx, uint32_t display_id, uint32_t profile_id);
uint32_t amni_cm_active_profile(const amni_cm_ctx_t* ctx, uint32_t display_id);
#endif
