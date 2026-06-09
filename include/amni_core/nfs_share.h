#ifndef AMNI_CORE_NFS_SHARE_H
#define AMNI_CORE_NFS_SHARE_H
#include <stdint.h>
#define AMNI_NFS_MAX 8u
#define AMNI_NFS_SERVER_MAX 48u
#define AMNI_NFS_EXPORT_MAX 64u
#define AMNI_NFS_MOUNT_MAX 64u
typedef struct{
    uint32_t in_use;
    uint32_t mounted;
    uint32_t version;
    char server[AMNI_NFS_SERVER_MAX];
    char export_path[AMNI_NFS_EXPORT_MAX];
    char mount_point[AMNI_NFS_MOUNT_MAX];
}amni_nfs_entry_t;
typedef struct{
    amni_nfs_entry_t entries[AMNI_NFS_MAX];
    uint64_t adds;
    uint64_t removes;
    uint64_t mounts;
    uint64_t unmounts;
    uint64_t rejected_dup_mount;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_version;
    uint64_t rejected_empty_export;
    uint64_t rejected_already_mounted;
    uint64_t rejected_not_mounted;
}amni_nfs_ctx_t;
void amni_nfs_init(amni_nfs_ctx_t* ctx);
int amni_nfs_add(amni_nfs_ctx_t* ctx, const char* server, const char* export_path, const char* mount_point, uint32_t version);
int amni_nfs_remove(amni_nfs_ctx_t* ctx, const char* mount_point);
int amni_nfs_mount(amni_nfs_ctx_t* ctx, const char* mount_point);
int amni_nfs_unmount(amni_nfs_ctx_t* ctx, const char* mount_point);
uint32_t amni_nfs_count(const amni_nfs_ctx_t* ctx);
uint32_t amni_nfs_mounted_count(const amni_nfs_ctx_t* ctx);
#endif
