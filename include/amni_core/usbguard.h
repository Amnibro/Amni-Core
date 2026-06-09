#ifndef AMNI_CORE_USBGUARD_H
#define AMNI_CORE_USBGUARD_H
#include <stdint.h>
#define AMNI_USBGUARD_MAX 16u
#define AMNI_USBGUARD_NAME_MAX 48u
#define AMNI_USBGUARD_POLICY_BLOCK 0u
#define AMNI_USBGUARD_POLICY_ALLOW 1u
typedef struct{
    uint32_t in_use;
    uint32_t vendor_id;
    uint32_t product_id;
    uint32_t override_policy;
    uint32_t has_override;
    char name[AMNI_USBGUARD_NAME_MAX];
}amni_usbguard_dev_t;
typedef struct{
    amni_usbguard_dev_t devs[AMNI_USBGUARD_MAX];
    uint32_t default_policy;
    uint64_t enrolls;
    uint64_t allows;
    uint64_t blocks;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_policy;
}amni_usbguard_ctx_t;
void amni_usbguard_init(amni_usbguard_ctx_t* ctx, uint32_t default_policy);
int amni_usbguard_enroll(amni_usbguard_ctx_t* ctx, const char* name, uint32_t vid, uint32_t pid);
int amni_usbguard_override(amni_usbguard_ctx_t* ctx, uint32_t vid, uint32_t pid, uint32_t policy);
int amni_usbguard_apply(amni_usbguard_ctx_t* ctx, uint32_t vid, uint32_t pid);
uint32_t amni_usbguard_count(const amni_usbguard_ctx_t* ctx);
#endif
