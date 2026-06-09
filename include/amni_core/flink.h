#ifndef AMNI_CORE_FLINK_H
#define AMNI_CORE_FLINK_H
#include <stdint.h>
#define AMNI_FLINK_MAX_JOBS 16u
#define AMNI_FLINK_MAX_CKPTS 32u
#define AMNI_FLINK_CREATED 0u
#define AMNI_FLINK_RUNNING 1u
#define AMNI_FLINK_SUSPENDED 2u
#define AMNI_FLINK_FINISHED 3u
typedef struct { uint32_t id; } amni_flink_ckpt_t;
typedef struct { char name[64]; uint32_t status; amni_flink_ckpt_t ckpts[AMNI_FLINK_MAX_CKPTS]; uint32_t n_ckpts; } amni_flink_job_t;
typedef struct { amni_flink_job_t jobs[AMNI_FLINK_MAX_JOBS]; uint32_t n_jobs; uint32_t ckpts_taken; uint32_t rejected_not_running; } amni_flink_t;
void amni_flink_init(amni_flink_t*);
uint32_t amni_flink_create(amni_flink_t*, const char*);
uint32_t amni_flink_start(amni_flink_t*, uint32_t);
uint32_t amni_flink_suspend(amni_flink_t*, uint32_t);
uint32_t amni_flink_resume(amni_flink_t*, uint32_t);
uint32_t amni_flink_finish(amni_flink_t*, uint32_t);
uint32_t amni_flink_checkpoint(amni_flink_t*, uint32_t);
#endif
