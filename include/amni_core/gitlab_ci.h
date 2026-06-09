#ifndef AMNI_CORE_GITLAB_CI_H
#define AMNI_CORE_GITLAB_CI_H
#include <stdint.h>
#define AMNI_GLCI_PIPE_MAX 16
#define AMNI_GLCI_JOB_MAX 32
#define AMNI_GLCI_NAME_MAX 48
#define AMNI_GLCI_ST_PENDING 0u
#define AMNI_GLCI_ST_RUNNING 1u
#define AMNI_GLCI_ST_PASSED 2u
#define AMNI_GLCI_ST_FAILED 3u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char ref[AMNI_GLCI_NAME_MAX];
    uint32_t job_count;
}amni_glci_pipe_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t pipe_idx;
    char name[AMNI_GLCI_NAME_MAX];
    uint32_t status;
}amni_glci_job_t;
typedef struct{
    amni_glci_pipe_t pipes[AMNI_GLCI_PIPE_MAX];
    amni_glci_job_t jobs[AMNI_GLCI_JOB_MAX];
    uint32_t next_id;
    uint64_t pipe_creates;
    uint64_t job_adds;
    uint64_t runs;
    uint64_t passes;
    uint64_t fails;
    uint64_t rejected_no_pipe;
    uint64_t rejected_unknown_job;
    uint64_t rejected_bad_status;
    uint64_t rejected_full;
}amni_glci_ctx_t;
void amni_glci_init(amni_glci_ctx_t* ctx);
uint32_t amni_glci_pipeline(amni_glci_ctx_t* ctx, const char* ref);
uint32_t amni_glci_add_job(amni_glci_ctx_t* ctx, uint32_t pipe_id, const char* name);
int amni_glci_run(amni_glci_ctx_t* ctx, uint32_t job_id);
int amni_glci_finish(amni_glci_ctx_t* ctx, uint32_t job_id, uint32_t ok);
#endif
