#ifndef AMNI_CORE_LUKS_H
#define AMNI_CORE_LUKS_H
#include <stdint.h>
#define AMNI_LUKS_MAX 4u
#define AMNI_LUKS_DEV_MAX 64u
#define AMNI_LUKS_NAME_MAX 32u
#define AMNI_LUKS_PASS_MAX 64u
typedef struct{
    uint32_t in_use;
    uint32_t unlocked;
    uint64_t pass_hash;
    char device[AMNI_LUKS_DEV_MAX];
    char name[AMNI_LUKS_NAME_MAX];
}amni_luks_vol_t;
typedef struct{
    amni_luks_vol_t vols[AMNI_LUKS_MAX];
    uint64_t adds;
    uint64_t removes;
    uint64_t unlocks;
    uint64_t locks;
    uint64_t rejected_dup_device;
    uint64_t rejected_dup_name;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_already_unlocked;
    uint64_t rejected_already_locked;
    uint64_t rejected_bad_pass;
}amni_luks_ctx_t;
void amni_luks_init(amni_luks_ctx_t* ctx);
int amni_luks_add(amni_luks_ctx_t* ctx, const char* device, const char* name, const char* passphrase);
int amni_luks_remove(amni_luks_ctx_t* ctx, const char* device);
int amni_luks_unlock(amni_luks_ctx_t* ctx, const char* device, const char* passphrase);
int amni_luks_lock(amni_luks_ctx_t* ctx, const char* device);
uint32_t amni_luks_count(const amni_luks_ctx_t* ctx);
uint32_t amni_luks_unlocked_count(const amni_luks_ctx_t* ctx);
#endif
