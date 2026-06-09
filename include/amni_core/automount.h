#ifndef AMNI_CORE_AUTOMOUNT_H
#define AMNI_CORE_AUTOMOUNT_H
#include <stdint.h>
#define AMNI_AUTOMOUNT_ENTRIES_MAX 8u
#define AMNI_AUTOMOUNT_PATH_MAX 96u
#define AMNI_AUTOMOUNT_FSTYPE_MAX 16u
#define AMNI_AUTOMOUNT_OPT_RO 0x01u
#define AMNI_AUTOMOUNT_OPT_NOEXEC 0x02u
#define AMNI_AUTOMOUNT_OPT_NOSUID 0x04u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char device[AMNI_AUTOMOUNT_PATH_MAX];
    char mountpoint[AMNI_AUTOMOUNT_PATH_MAX];
    char fstype[AMNI_AUTOMOUNT_FSTYPE_MAX];
    uint32_t options;
    uint32_t mounted;
    uint64_t mounted_at_ms;
}amni_automount_entry_t;
typedef struct{
    amni_automount_entry_t entries[AMNI_AUTOMOUNT_ENTRIES_MAX];
    uint32_t next_id;
    uint64_t now_ms;
    uint64_t mounts_ok;
    uint64_t unmounts_ok;
    uint64_t rejected_bad_fstype;
    uint64_t rejected_already_mounted;
    uint64_t rejected_full;
}amni_automount_ctx_t;
void amni_automount_init(amni_automount_ctx_t* ctx);
uint32_t amni_automount_add(amni_automount_ctx_t* ctx, const char* device, const char* mountpoint, const char* fstype, uint32_t options);
int amni_automount_mount(amni_automount_ctx_t* ctx, uint32_t id);
int amni_automount_unmount(amni_automount_ctx_t* ctx, uint32_t id);
int amni_automount_remove(amni_automount_ctx_t* ctx, uint32_t id);
amni_automount_entry_t* amni_automount_find(amni_automount_ctx_t* ctx, uint32_t id);
#endif
