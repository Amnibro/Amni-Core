#ifndef AMNI_CORE_FWUPD_H
#define AMNI_CORE_FWUPD_H
#include <stdint.h>
#define AMNI_FWUPD_MAX 8u
#define AMNI_FWUPD_GUID_MAX 40u
#define AMNI_FWUPD_VENDOR_MAX 32u
#define AMNI_FWUPD_VER_MAX 24u
typedef struct{
    uint32_t in_use;
    uint32_t pending;
    uint64_t sig_hash;
    char guid[AMNI_FWUPD_GUID_MAX];
    char vendor[AMNI_FWUPD_VENDOR_MAX];
    char current[AMNI_FWUPD_VER_MAX];
    char pending_ver[AMNI_FWUPD_VER_MAX];
}amni_fwupd_dev_t;
typedef struct{
    amni_fwupd_dev_t devs[AMNI_FWUPD_MAX];
    uint64_t enrolls;
    uint64_t stages;
    uint64_t applies;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_unsigned;
    uint64_t rejected_no_pending;
    uint64_t rejected_bad_sig;
}amni_fwupd_ctx_t;
void amni_fwupd_init(amni_fwupd_ctx_t* ctx);
int amni_fwupd_enroll(amni_fwupd_ctx_t* ctx, const char* guid, const char* vendor, const char* current);
int amni_fwupd_stage(amni_fwupd_ctx_t* ctx, const char* guid, const char* new_version, uint64_t sig_hash);
int amni_fwupd_apply(amni_fwupd_ctx_t* ctx, const char* guid, uint64_t expected_sig);
uint32_t amni_fwupd_count(const amni_fwupd_ctx_t* ctx);
uint32_t amni_fwupd_pending_count(const amni_fwupd_ctx_t* ctx);
#endif
