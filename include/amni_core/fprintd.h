#ifndef AMNI_CORE_FPRINTD_H
#define AMNI_CORE_FPRINTD_H
#include <stdint.h>
#define AMNI_FP_MAX 16
#define AMNI_FP_USER_MAX 32
#define AMNI_FP_FINGER_LEFT_THUMB  0u
#define AMNI_FP_FINGER_LEFT_INDEX  1u
#define AMNI_FP_FINGER_RIGHT_THUMB 2u
#define AMNI_FP_FINGER_RIGHT_INDEX 3u
typedef struct{
    uint32_t in_use;
    char user[AMNI_FP_USER_MAX];
    uint32_t finger;
    uint32_t template_id;
    uint64_t verifies;
    uint64_t failures;
}amni_fp_enroll_t;
typedef struct{
    amni_fp_enroll_t enrolls[AMNI_FP_MAX];
    uint32_t next_template;
    uint64_t enrolls_total;
    uint64_t deletes;
    uint64_t verifies;
    uint64_t failures;
    uint64_t rejected_bad_finger;
    uint64_t rejected_dup_enroll;
    uint64_t rejected_not_enrolled;
    uint64_t rejected_full;
}amni_fp_ctx_t;
void amni_fp_init(amni_fp_ctx_t* ctx);
uint32_t amni_fp_enroll(amni_fp_ctx_t* ctx, const char* user, uint32_t finger);
int amni_fp_verify(amni_fp_ctx_t* ctx, const char* user, uint32_t finger, uint32_t template_id);
int amni_fp_delete(amni_fp_ctx_t* ctx, uint32_t template_id);
uint32_t amni_fp_count(const amni_fp_ctx_t* ctx);
#endif
