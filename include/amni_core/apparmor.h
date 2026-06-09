#ifndef AMNI_CORE_APPARMOR_H
#define AMNI_CORE_APPARMOR_H
#include <stdint.h>
#define AMNI_AA_MAX 16
#define AMNI_AA_NAME_MAX 32
#define AMNI_AA_PATH_MAX 64
#define AMNI_AA_MODE_ENFORCE  0u
#define AMNI_AA_MODE_COMPLAIN 1u
#define AMNI_AA_MODE_DISABLED 2u
typedef struct{
    uint32_t in_use;
    char name[AMNI_AA_NAME_MAX];
    char path_prefix[AMNI_AA_PATH_MAX];
    uint32_t mode;
    uint64_t allows;
    uint64_t denies;
}amni_aa_profile_t;
typedef struct{
    amni_aa_profile_t profiles[AMNI_AA_MAX];
    uint64_t loads;
    uint64_t mode_changes;
    uint64_t rejected_bad_mode;
    uint64_t rejected_dup_profile;
    uint64_t rejected_full;
    uint64_t rejected_no_match;
}amni_aa_ctx_t;
void amni_aa_init(amni_aa_ctx_t* ctx);
int amni_aa_load(amni_aa_ctx_t* ctx, const char* name, const char* path_prefix, uint32_t mode);
int amni_aa_set_mode(amni_aa_ctx_t* ctx, const char* name, uint32_t mode);
int amni_aa_check(amni_aa_ctx_t* ctx, const char* name, const char* path);
uint32_t amni_aa_count(const amni_aa_ctx_t* ctx);
#endif
