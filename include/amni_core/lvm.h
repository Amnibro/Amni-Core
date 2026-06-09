#ifndef AMNI_CORE_LVM_H
#define AMNI_CORE_LVM_H
#include <stdint.h>
#define AMNI_LVM_PVS_MAX 8u
#define AMNI_LVM_VGS_MAX 4u
#define AMNI_LVM_LVS_MAX 16u
#define AMNI_LVM_NAME_MAX 32u
#define AMNI_LVM_PE_SIZE_BYTES (4u*1024u*1024u)
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_LVM_NAME_MAX];
    uint64_t size_bytes;
    uint32_t vg_id;
    uint32_t used_extents;
    uint32_t total_extents;
}amni_lvm_pv_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_LVM_NAME_MAX];
    uint32_t pv_ids[AMNI_LVM_PVS_MAX];
    uint32_t pv_count;
    uint32_t total_extents;
    uint32_t free_extents;
}amni_lvm_vg_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_LVM_NAME_MAX];
    uint32_t vg_id;
    uint32_t extents;
    uint32_t active;
}amni_lvm_lv_t;
typedef struct{
    amni_lvm_pv_t pvs[AMNI_LVM_PVS_MAX];
    amni_lvm_vg_t vgs[AMNI_LVM_VGS_MAX];
    amni_lvm_lv_t lvs[AMNI_LVM_LVS_MAX];
    uint32_t next_id;
    uint64_t rejected_size;
    uint64_t rejected_active_lv;
    uint64_t rejected_nospace;
    uint64_t rejected_notfound;
}amni_lvm_ctx_t;
void amni_lvm_init(amni_lvm_ctx_t* ctx);
uint32_t amni_lvm_pv_create(amni_lvm_ctx_t* ctx, const char* name, uint64_t size_bytes);
uint32_t amni_lvm_vg_create(amni_lvm_ctx_t* ctx, const char* name);
int amni_lvm_vg_extend(amni_lvm_ctx_t* ctx, uint32_t vg_id, uint32_t pv_id);
uint32_t amni_lvm_lv_create(amni_lvm_ctx_t* ctx, uint32_t vg_id, const char* name, uint32_t extents);
int amni_lvm_lv_activate(amni_lvm_ctx_t* ctx, uint32_t lv_id);
int amni_lvm_lv_remove(amni_lvm_ctx_t* ctx, uint32_t lv_id);
int amni_lvm_vg_remove(amni_lvm_ctx_t* ctx, uint32_t vg_id);
amni_lvm_vg_t* amni_lvm_vg_find(amni_lvm_ctx_t* ctx, uint32_t id);
amni_lvm_lv_t* amni_lvm_lv_find(amni_lvm_ctx_t* ctx, uint32_t id);
#endif
