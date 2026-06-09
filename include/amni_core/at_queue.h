#ifndef AMNI_CORE_AT_QUEUE_H
#define AMNI_CORE_AT_QUEUE_H
#include <stdint.h>
#define AMNI_AT_MAX 16u
#define AMNI_AT_CMD_MAX 96u
typedef struct{
    uint32_t in_use;
    uint32_t job_id;
    uint32_t fired;
    uint64_t run_at;
    char cmd[AMNI_AT_CMD_MAX];
}amni_at_job_t;
typedef struct{
    amni_at_job_t jobs[AMNI_AT_MAX];
    uint32_t next_id;
    uint64_t now_secs;
    uint64_t enqueues;
    uint64_t fires;
    uint64_t cancels;
    uint64_t rejected_full;
    uint64_t rejected_in_past;
    uint64_t rejected_unknown;
}amni_at_ctx_t;
void amni_at_init(amni_at_ctx_t* ctx, uint64_t now_secs);
uint32_t amni_at_enqueue(amni_at_ctx_t* ctx, const char* cmd, uint64_t run_at);
int amni_at_cancel(amni_at_ctx_t* ctx, uint32_t job_id);
uint32_t amni_at_tick(amni_at_ctx_t* ctx, uint64_t now_secs);
uint32_t amni_at_pending_count(const amni_at_ctx_t* ctx);
#endif
