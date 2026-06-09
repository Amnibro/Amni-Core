#ifndef AMNI_CORE_JENKINS_H
#define AMNI_CORE_JENKINS_H
#include <stdint.h>
#define AMNI_JENKINS_JOB_MAX 16
#define AMNI_JENKINS_BUILD_MAX 32
#define AMNI_JENKINS_NAME_MAX 48
#define AMNI_JENKINS_ST_QUEUED 0u
#define AMNI_JENKINS_ST_RUNNING 1u
#define AMNI_JENKINS_ST_SUCCESS 2u
#define AMNI_JENKINS_ST_FAILED 3u
typedef struct{
    uint32_t in_use;
    char name[AMNI_JENKINS_NAME_MAX];
}amni_jenkins_job_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t job_idx;
    uint32_t status;
}amni_jenkins_build_t;
typedef struct{
    amni_jenkins_job_t jobs[AMNI_JENKINS_JOB_MAX];
    amni_jenkins_build_t builds[AMNI_JENKINS_BUILD_MAX];
    uint32_t next_id;
    uint64_t job_adds;
    uint64_t triggers;
    uint64_t starts;
    uint64_t successes;
    uint64_t failures;
    uint64_t rejected_dup_job;
    uint64_t rejected_no_job;
    uint64_t rejected_unknown_build;
    uint64_t rejected_bad_status;
    uint64_t rejected_full;
}amni_jenkins_ctx_t;
void amni_jenkins_init(amni_jenkins_ctx_t* ctx);
int amni_jenkins_add_job(amni_jenkins_ctx_t* ctx, const char* name);
uint32_t amni_jenkins_trigger(amni_jenkins_ctx_t* ctx, const char* job);
int amni_jenkins_start(amni_jenkins_ctx_t* ctx, uint32_t build_id);
int amni_jenkins_complete(amni_jenkins_ctx_t* ctx, uint32_t build_id, uint32_t ok);
#endif
