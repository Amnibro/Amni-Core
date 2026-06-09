#ifndef AMNI_CORE_FSTAB_H
#define AMNI_CORE_FSTAB_H
#include <stdint.h>
#define AMNI_FSTAB_MAX 8u
#define AMNI_FSTAB_DEV_MAX 64u
#define AMNI_FSTAB_MOUNT_MAX 64u
#define AMNI_FSTAB_FS_MAX 16u
#define AMNI_FSTAB_OPTS_MAX 64u
typedef struct{
    uint32_t in_use;
    uint32_t mounted;
    char device[AMNI_FSTAB_DEV_MAX];
    char mount_point[AMNI_FSTAB_MOUNT_MAX];
    char fs_type[AMNI_FSTAB_FS_MAX];
    char options[AMNI_FSTAB_OPTS_MAX];
}amni_fstab_entry_t;
typedef struct{
    amni_fstab_entry_t entries[AMNI_FSTAB_MAX];
    uint64_t adds;
    uint64_t removes;
    uint64_t mounts;
    uint64_t unmounts;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_already_mounted;
    uint64_t rejected_not_mounted;
    uint64_t rejected_unknown;
}amni_fstab_ctx_t;
void amni_fstab_init(amni_fstab_ctx_t* ctx);
int amni_fstab_add(amni_fstab_ctx_t* ctx, const char* device, const char* mount_point, const char* fs_type, const char* options);
int amni_fstab_remove(amni_fstab_ctx_t* ctx, const char* mount_point);
int amni_fstab_mount(amni_fstab_ctx_t* ctx, const char* mount_point);
int amni_fstab_unmount(amni_fstab_ctx_t* ctx, const char* mount_point);
uint32_t amni_fstab_count(const amni_fstab_ctx_t* ctx);
uint32_t amni_fstab_mounted_count(const amni_fstab_ctx_t* ctx);
#endif
