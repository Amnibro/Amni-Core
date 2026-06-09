#ifndef AMNI_CORE_CUPSD_H
#define AMNI_CORE_CUPSD_H
#include <stdint.h>
#define AMNI_CUPSD_QUEUE_MAX 4u
#define AMNI_CUPSD_JOB_MAX 8u
#define AMNI_CUPSD_NAME_MAX 32u
#define AMNI_CUPSD_URI_MAX 96u
#define AMNI_CUPSD_FILE_MAX 64u
#define AMNI_CUPSD_JOB_PENDING    0u
#define AMNI_CUPSD_JOB_PROCESSING 1u
#define AMNI_CUPSD_JOB_COMPLETED  2u
#define AMNI_CUPSD_JOB_ABORTED    3u
typedef struct{
    uint32_t in_use;
    uint32_t job_id;
    uint32_t state;
    uint64_t bytes;
    char file[AMNI_CUPSD_FILE_MAX];
}amni_cupsd_job_t;
typedef struct{
    uint32_t in_use;
    uint32_t enabled;
    uint32_t accepting;
    char name[AMNI_CUPSD_NAME_MAX];
    char device_uri[AMNI_CUPSD_URI_MAX];
    amni_cupsd_job_t jobs[AMNI_CUPSD_JOB_MAX];
}amni_cupsd_queue_t;
typedef struct{
    amni_cupsd_queue_t queues[AMNI_CUPSD_QUEUE_MAX];
    uint32_t next_job_id;
    uint64_t queue_adds;
    uint64_t prints;
    uint64_t completes;
    uint64_t aborts;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_disabled;
    uint64_t rejected_empty_file;
    uint64_t rejected_job_full;
}amni_cupsd_ctx_t;
void amni_cupsd_init(amni_cupsd_ctx_t* ctx);
int amni_cupsd_add_queue(amni_cupsd_ctx_t* ctx, const char* name, const char* device_uri);
int amni_cupsd_enable_queue(amni_cupsd_ctx_t* ctx, const char* name, uint32_t enabled);
uint32_t amni_cupsd_print(amni_cupsd_ctx_t* ctx, const char* queue_name, const char* file, uint64_t bytes);
int amni_cupsd_complete(amni_cupsd_ctx_t* ctx, uint32_t job_id);
int amni_cupsd_abort(amni_cupsd_ctx_t* ctx, uint32_t job_id);
uint32_t amni_cupsd_queue_count(const amni_cupsd_ctx_t* ctx);
uint32_t amni_cupsd_pending_count(const amni_cupsd_ctx_t* ctx);
#endif
