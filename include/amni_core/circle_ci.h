#ifndef AMNI_CORE_CIRCLE_CI_H
#define AMNI_CORE_CIRCLE_CI_H
#include <stdint.h>
#define AMNI_CIRCLE_WF_MAX 16
#define AMNI_CIRCLE_JOB_MAX 32
#define AMNI_CIRCLE_NAME_MAX 48
#define AMNI_CIRCLE_ST_QUEUED 0u
#define AMNI_CIRCLE_ST_RUNNING 1u
#define AMNI_CIRCLE_ST_DONE 2u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_CIRCLE_NAME_MAX];
    uint32_t job_count;
}amni_circle_wf_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t wf_idx;
    char name[AMNI_CIRCLE_NAME_MAX];
    uint32_t status;
    uint32_t ok;
}amni_circle_job_t;
typedef struct{
    amni_circle_wf_t wfs[AMNI_CIRCLE_WF_MAX];
    amni_circle_job_t jobs[AMNI_CIRCLE_JOB_MAX];
    uint32_t next_id;
    uint64_t wf_creates;
    uint64_t job_adds;
    uint64_t starts;
    uint64_t successes;
    uint64_t failures;
    uint64_t rejected_no_wf;
    uint64_t rejected_unknown_job;
    uint64_t rejected_bad_status;
    uint64_t rejected_full;
}amni_circle_ctx_t;
void amni_circle_init(amni_circle_ctx_t* ctx);
uint32_t amni_circle_workflow(amni_circle_ctx_t* ctx, const char* name);
uint32_t amni_circle_job(amni_circle_ctx_t* ctx, uint32_t wf_id, const char* name);
int amni_circle_start(amni_circle_ctx_t* ctx, uint32_t job_id);
int amni_circle_finish(amni_circle_ctx_t* ctx, uint32_t job_id, uint32_t ok);
#endif
