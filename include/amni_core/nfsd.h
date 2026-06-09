#ifndef AMNI_CORE_NFSD_H
#define AMNI_CORE_NFSD_H
#include <stdint.h>
#define AMNI_NFSD_EXPORT_MAX 8
#define AMNI_NFSD_MOUNT_MAX 8
#define AMNI_NFSD_PATH_MAX 48
#define AMNI_NFSD_HOST_MAX 24
typedef struct{
    uint32_t in_use;
    char path[AMNI_NFSD_PATH_MAX];
    uint32_t read_only;
}amni_nfsd_export_t;
typedef struct{
    uint32_t in_use;
    uint32_t export_idx;
    char host[AMNI_NFSD_HOST_MAX];
    uint64_t bytes_read;
    uint64_t bytes_written;
}amni_nfsd_mount_t;
typedef struct{
    amni_nfsd_export_t exports[AMNI_NFSD_EXPORT_MAX];
    amni_nfsd_mount_t mounts[AMNI_NFSD_MOUNT_MAX];
    uint64_t export_adds;
    uint64_t mounts_total;
    uint64_t unmounts;
    uint64_t reads;
    uint64_t writes;
    uint64_t rejected_dup_export;
    uint64_t rejected_unknown_export;
    uint64_t rejected_readonly_write;
    uint64_t rejected_full;
    uint64_t rejected_unknown_mount;
}amni_nfsd_ctx_t;
void amni_nfsd_init(amni_nfsd_ctx_t* ctx);
int amni_nfsd_export(amni_nfsd_ctx_t* ctx, const char* path, uint32_t read_only);
uint32_t amni_nfsd_mount(amni_nfsd_ctx_t* ctx, const char* path, const char* host);
int amni_nfsd_read(amni_nfsd_ctx_t* ctx, uint32_t mount_id, uint64_t bytes);
int amni_nfsd_write(amni_nfsd_ctx_t* ctx, uint32_t mount_id, uint64_t bytes);
int amni_nfsd_unmount(amni_nfsd_ctx_t* ctx, uint32_t mount_id);
#endif
