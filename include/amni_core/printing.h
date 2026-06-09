#ifndef AMNI_CORE_PRINTING_H
#define AMNI_CORE_PRINTING_H
#include <stdint.h>
#define AMNI_PRINT_JOBS_MAX 16u
#define AMNI_PRINT_NAME_MAX 32u
#define AMNI_PRINT_JOB_BYTES_CAP (16u*1024u*1024u)
#define AMNI_PRINT_STATE_PENDING 0u
#define AMNI_PRINT_STATE_PROCESSING 1u
#define AMNI_PRINT_STATE_COMPLETED 2u
#define AMNI_PRINT_STATE_CANCELLED 3u
#define AMNI_PRINT_STATE_ABORTED 4u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char owner[AMNI_PRINT_NAME_MAX];
    char printer[AMNI_PRINT_NAME_MAX];
    uint32_t state;
    uint32_t bytes;
    uint64_t submitted_at_ms;
}amni_print_job_t;
typedef struct{
    amni_print_job_t jobs[AMNI_PRINT_JOBS_MAX];
    uint32_t next_id;
    uint64_t now_ms;
    uint64_t submitted;
    uint64_t completed;
    uint64_t cancelled;
    uint64_t rejected_size;
    uint64_t rejected_full;
    uint64_t rejected_control_chars;
}amni_print_ctx_t;
void amni_print_init(amni_print_ctx_t* ctx);
uint32_t amni_print_submit(amni_print_ctx_t* ctx, const char* owner, const char* printer, const uint8_t* data, uint32_t bytes);
int amni_print_start(amni_print_ctx_t* ctx, uint32_t id);
int amni_print_complete(amni_print_ctx_t* ctx, uint32_t id);
int amni_print_cancel(amni_print_ctx_t* ctx, uint32_t id);
amni_print_job_t* amni_print_find(amni_print_ctx_t* ctx, uint32_t id);
uint32_t amni_print_pending(const amni_print_ctx_t* ctx);
#endif
