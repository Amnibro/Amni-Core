#ifndef AMNI_CORE_DKMS_H
#define AMNI_CORE_DKMS_H
#include <stdint.h>
#define AMNI_DKMS_MAX 8u
#define AMNI_DKMS_NAME_MAX 32u
#define AMNI_DKMS_VER_MAX 24u
#define AMNI_DKMS_KVER_MAX 24u
#define AMNI_DKMS_STATE_ADDED  0u
#define AMNI_DKMS_STATE_BUILT  1u
#define AMNI_DKMS_STATE_INSTALLED 2u
typedef struct{
    uint32_t in_use;
    uint32_t state;
    char module[AMNI_DKMS_NAME_MAX];
    char version[AMNI_DKMS_VER_MAX];
    char kernel[AMNI_DKMS_KVER_MAX];
}amni_dkms_rec_t;
typedef struct{
    amni_dkms_rec_t recs[AMNI_DKMS_MAX];
    char active_kernel[AMNI_DKMS_KVER_MAX];
    uint64_t registers;
    uint64_t builds;
    uint64_t installs;
    uint64_t removes;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_inactive_kernel;
    uint64_t rejected_not_built;
}amni_dkms_ctx_t;
void amni_dkms_init(amni_dkms_ctx_t* ctx, const char* active_kernel);
int amni_dkms_register(amni_dkms_ctx_t* ctx, const char* module, const char* version, const char* kernel);
int amni_dkms_build(amni_dkms_ctx_t* ctx, const char* module, const char* version);
int amni_dkms_install(amni_dkms_ctx_t* ctx, const char* module, const char* version);
int amni_dkms_remove(amni_dkms_ctx_t* ctx, const char* module, const char* version);
uint32_t amni_dkms_count(const amni_dkms_ctx_t* ctx);
#endif
