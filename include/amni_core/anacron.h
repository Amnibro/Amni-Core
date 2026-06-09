#ifndef AMNI_CORE_ANACRON_H
#define AMNI_CORE_ANACRON_H
#include <stdint.h>
#define AMNI_ANACRON_MAX 8u
#define AMNI_ANACRON_NAME_MAX 32u
#define AMNI_ANACRON_CMD_MAX 96u
typedef struct{
    uint32_t in_use;
    uint32_t period_days;
    uint32_t last_run_day;
    uint32_t has_run;
    char name[AMNI_ANACRON_NAME_MAX];
    char cmd[AMNI_ANACRON_CMD_MAX];
}amni_anacron_job_t;
typedef struct{
    amni_anacron_job_t jobs[AMNI_ANACRON_MAX];
    uint64_t registers;
    uint64_t runs;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_zero_period;
}amni_anacron_ctx_t;
void amni_anacron_init(amni_anacron_ctx_t* ctx);
int amni_anacron_register(amni_anacron_ctx_t* ctx, const char* name, uint32_t period_days, const char* cmd);
uint32_t amni_anacron_run(amni_anacron_ctx_t* ctx, uint32_t now_day);
int amni_anacron_last_run(const amni_anacron_ctx_t* ctx, const char* name, uint32_t* out_day);
uint32_t amni_anacron_count(const amni_anacron_ctx_t* ctx);
#endif
