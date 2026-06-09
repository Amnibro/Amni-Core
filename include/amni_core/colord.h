#ifndef AMNI_CORE_COLORD_H
#define AMNI_CORE_COLORD_H
#include <stdint.h>
#define AMNI_COLORD_DEV_MAX 8u
#define AMNI_COLORD_PROF_MAX 8u
#define AMNI_COLORD_ID_MAX 32u
#define AMNI_COLORD_KIND_DISPLAY 0u
#define AMNI_COLORD_KIND_PRINTER 1u
#define AMNI_COLORD_KIND_SCANNER 2u
#define AMNI_COLORD_KIND_WEBCAM  3u
#define AMNI_COLORD_CS_RGB  0u
#define AMNI_COLORD_CS_CMYK 1u
#define AMNI_COLORD_CS_GRAY 2u
#define AMNI_COLORD_CS_XYZ  3u
typedef struct{
    uint32_t in_use;
    uint32_t colorspace;
    char profile_id[AMNI_COLORD_ID_MAX];
}amni_colord_profile_t;
typedef struct{
    uint32_t in_use;
    uint32_t kind;
    uint32_t default_profile_idx;
    uint32_t has_default;
    char device_id[AMNI_COLORD_ID_MAX];
    amni_colord_profile_t profiles[AMNI_COLORD_PROF_MAX];
}amni_colord_dev_t;
typedef struct{
    amni_colord_dev_t devs[AMNI_COLORD_DEV_MAX];
    uint64_t dev_adds;
    uint64_t profile_binds;
    uint64_t default_sets;
    uint64_t rejected_dup_dev;
    uint64_t rejected_full_dev;
    uint64_t rejected_unknown_dev;
    uint64_t rejected_bad_kind;
    uint64_t rejected_bad_cs;
    uint64_t rejected_dup_profile;
    uint64_t rejected_full_profile;
    uint64_t rejected_unknown_profile;
}amni_colord_ctx_t;
void amni_colord_init(amni_colord_ctx_t* ctx);
int amni_colord_add_device(amni_colord_ctx_t* ctx, const char* device_id, uint32_t kind);
int amni_colord_bind_profile(amni_colord_ctx_t* ctx, const char* device_id, const char* profile_id, uint32_t colorspace);
int amni_colord_set_default(amni_colord_ctx_t* ctx, const char* device_id, const char* profile_id);
uint32_t amni_colord_count(const amni_colord_ctx_t* ctx);
#endif
