#ifndef AMNI_CORE_BOLT_H
#define AMNI_CORE_BOLT_H
#include <stdint.h>
#define AMNI_BOLT_MAX 8u
#define AMNI_BOLT_UUID_MAX 40u
#define AMNI_BOLT_VENDOR_MAX 32u
#define AMNI_BOLT_POLICY_AUTO   0u
#define AMNI_BOLT_POLICY_MANUAL 1u
#define AMNI_BOLT_POLICY_NONE   2u
typedef struct{
    uint32_t in_use;
    uint32_t enrolled;
    uint32_t authorized;
    uint32_t policy;
    char uuid[AMNI_BOLT_UUID_MAX];
    char vendor[AMNI_BOLT_VENDOR_MAX];
}amni_bolt_dev_t;
typedef struct{
    amni_bolt_dev_t devs[AMNI_BOLT_MAX];
    uint64_t enrolls;
    uint64_t authorizes;
    uint64_t forgets;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_policy;
    uint64_t rejected_not_enrolled;
}amni_bolt_ctx_t;
void amni_bolt_init(amni_bolt_ctx_t* ctx);
int amni_bolt_enroll(amni_bolt_ctx_t* ctx, const char* uuid, const char* vendor, uint32_t policy);
int amni_bolt_authorize(amni_bolt_ctx_t* ctx, const char* uuid);
int amni_bolt_forget(amni_bolt_ctx_t* ctx, const char* uuid);
uint32_t amni_bolt_count(const amni_bolt_ctx_t* ctx);
uint32_t amni_bolt_authorized_count(const amni_bolt_ctx_t* ctx);
#endif
