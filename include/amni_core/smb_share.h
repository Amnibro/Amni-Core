#ifndef AMNI_CORE_SMB_SHARE_H
#define AMNI_CORE_SMB_SHARE_H
#include <stdint.h>
#define AMNI_SMB_MAX 8u
#define AMNI_SMB_SERVER_MAX 48u
#define AMNI_SMB_SHARE_MAX 32u
#define AMNI_SMB_MOUNT_MAX 64u
#define AMNI_SMB_USER_MAX 32u
typedef struct{
    uint32_t in_use;
    uint32_t mounted;
    char server[AMNI_SMB_SERVER_MAX];
    char share[AMNI_SMB_SHARE_MAX];
    char mount_point[AMNI_SMB_MOUNT_MAX];
    char user[AMNI_SMB_USER_MAX];
}amni_smb_entry_t;
typedef struct{
    amni_smb_entry_t entries[AMNI_SMB_MAX];
    uint64_t adds;
    uint64_t removes;
    uint64_t mounts;
    uint64_t unmounts;
    uint64_t rejected_dup_mount;
    uint64_t rejected_dup_share;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_already_mounted;
    uint64_t rejected_not_mounted;
}amni_smb_ctx_t;
void amni_smb_init(amni_smb_ctx_t* ctx);
int amni_smb_add(amni_smb_ctx_t* ctx, const char* server, const char* share, const char* mount_point, const char* user);
int amni_smb_remove(amni_smb_ctx_t* ctx, const char* mount_point);
int amni_smb_mount(amni_smb_ctx_t* ctx, const char* mount_point);
int amni_smb_unmount(amni_smb_ctx_t* ctx, const char* mount_point);
uint32_t amni_smb_count(const amni_smb_ctx_t* ctx);
uint32_t amni_smb_mounted_count(const amni_smb_ctx_t* ctx);
#endif
