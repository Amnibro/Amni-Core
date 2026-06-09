#ifndef AMNI_CORE_OVERLAYFS_H
#define AMNI_CORE_OVERLAYFS_H
#include <stdint.h>
#define AMNI_OVL_MOUNTS_MAX 4u
#define AMNI_OVL_LAYERS_MAX 8u
#define AMNI_OVL_FILES_MAX 32u
#define AMNI_OVL_PATH_MAX 64u
typedef struct{
    uint32_t in_use;
    char path[AMNI_OVL_PATH_MAX];
    uint32_t layer_idx;
    uint32_t whiteout;
    uint64_t size;
}amni_ovl_file_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char mountpoint[AMNI_OVL_PATH_MAX];
    uint32_t lower_count;
    uint32_t upper_layer;
    amni_ovl_file_t files[AMNI_OVL_FILES_MAX];
    uint32_t file_count;
}amni_ovl_mount_t;
typedef struct{
    amni_ovl_mount_t mounts[AMNI_OVL_MOUNTS_MAX];
    uint32_t next_id;
    uint64_t mounted;
    uint64_t writes;
    uint64_t whiteouts;
    uint64_t rejected_full;
    uint64_t rejected_no_layers;
    uint64_t rejected_lower_write;
    uint64_t rejected_files_full;
}amni_ovl_ctx_t;
void amni_ovl_init(amni_ovl_ctx_t* ctx);
uint32_t amni_ovl_mount(amni_ovl_ctx_t* ctx, const char* mountpoint, uint32_t lower_count);
amni_ovl_mount_t* amni_ovl_find(amni_ovl_ctx_t* ctx, uint32_t id);
int amni_ovl_write(amni_ovl_ctx_t* ctx, uint32_t id, const char* path, uint64_t size);
int amni_ovl_seed_lower(amni_ovl_ctx_t* ctx, uint32_t id, const char* path, uint32_t layer_idx, uint64_t size);
int amni_ovl_whiteout(amni_ovl_ctx_t* ctx, uint32_t id, const char* path);
const amni_ovl_file_t* amni_ovl_lookup(const amni_ovl_ctx_t* ctx, uint32_t id, const char* path);
#endif
