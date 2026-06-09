#ifndef AMNI_CORE_UDISKS2_H
#define AMNI_CORE_UDISKS2_H
#include <stdint.h>
#define AMNI_UD_MAX 8
#define AMNI_UD_PATH_MAX 32
#define AMNI_UD_FS_MAX 12
#define AMNI_UD_MNT_MAX 48
typedef struct{
    uint32_t in_use;
    uint32_t present;
    uint32_t mounted;
    char dev[AMNI_UD_PATH_MAX];
    char fs[AMNI_UD_FS_MAX];
    char mount_point[AMNI_UD_MNT_MAX];
    uint64_t size_bytes;
}amni_ud_dev_t;
typedef struct{
    amni_ud_dev_t devs[AMNI_UD_MAX];
    uint64_t attaches;
    uint64_t detaches;
    uint64_t mounts;
    uint64_t unmounts;
    uint64_t rejected_dup;
    uint64_t rejected_not_present;
    uint64_t rejected_already_mounted;
    uint64_t rejected_not_mounted;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_ud_ctx_t;
void amni_ud_init(amni_ud_ctx_t* ctx);
int amni_ud_attach(amni_ud_ctx_t* ctx, const char* dev, const char* fs, uint64_t size);
int amni_ud_detach(amni_ud_ctx_t* ctx, const char* dev);
int amni_ud_mount(amni_ud_ctx_t* ctx, const char* dev, const char* mount_point);
int amni_ud_unmount(amni_ud_ctx_t* ctx, const char* dev);
uint32_t amni_ud_count(const amni_ud_ctx_t* ctx);
#endif
