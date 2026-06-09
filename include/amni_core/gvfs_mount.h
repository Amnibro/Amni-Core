#ifndef AMNI_CORE_GVFS_MOUNT_H
#define AMNI_CORE_GVFS_MOUNT_H
#include <stdint.h>
#define AMNI_GVFS_MAX 8u
#define AMNI_GVFS_URI_MAX 96u
#define AMNI_GVFS_LABEL_MAX 48u
#define AMNI_GVFS_SCHEME_SMB   1u
#define AMNI_GVFS_SCHEME_FTP   2u
#define AMNI_GVFS_SCHEME_SFTP  3u
#define AMNI_GVFS_SCHEME_DAV   4u
#define AMNI_GVFS_SCHEME_TRASH 5u
#define AMNI_GVFS_SCHEME_RECENT 6u
typedef struct{
    uint32_t in_use;
    uint32_t mounted;
    uint32_t scheme;
    char uri[AMNI_GVFS_URI_MAX];
    char label[AMNI_GVFS_LABEL_MAX];
}amni_gvfs_mount_t;
typedef struct{
    amni_gvfs_mount_t mounts[AMNI_GVFS_MAX];
    uint64_t adds;
    uint64_t removes;
    uint64_t mounts_ok;
    uint64_t unmounts;
    uint64_t rejected_dup_uri;
    uint64_t rejected_bad_scheme;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_already_mounted;
    uint64_t rejected_not_mounted;
}amni_gvfs_ctx_t;
void amni_gvfs_init(amni_gvfs_ctx_t* ctx);
int amni_gvfs_add(amni_gvfs_ctx_t* ctx, const char* uri, const char* label, uint32_t scheme);
int amni_gvfs_remove(amni_gvfs_ctx_t* ctx, const char* uri);
int amni_gvfs_mount(amni_gvfs_ctx_t* ctx, const char* uri);
int amni_gvfs_unmount(amni_gvfs_ctx_t* ctx, const char* uri);
uint32_t amni_gvfs_count(const amni_gvfs_ctx_t* ctx);
uint32_t amni_gvfs_mounted_count(const amni_gvfs_ctx_t* ctx);
#endif
