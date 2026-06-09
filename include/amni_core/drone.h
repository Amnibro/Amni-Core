#ifndef AMNI_CORE_DRONE_H
#define AMNI_CORE_DRONE_H
#include <stdint.h>
#define AMNI_DRONE_PIPE_MAX 16
#define AMNI_DRONE_STEP_MAX 32
#define AMNI_DRONE_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_DRONE_NAME_MAX];
    uint32_t step_count;
    uint32_t next_step_seq;
}amni_drone_pipe_t;
typedef struct{
    uint32_t in_use;
    uint32_t pipe_idx;
    uint32_t seq;
    char name[AMNI_DRONE_NAME_MAX];
    uint32_t done;
}amni_drone_step_t;
typedef struct{
    amni_drone_pipe_t pipes[AMNI_DRONE_PIPE_MAX];
    amni_drone_step_t steps[AMNI_DRONE_STEP_MAX];
    uint32_t next_id;
    uint64_t pipe_creates;
    uint64_t step_adds;
    uint64_t step_runs;
    uint64_t rejected_dup_pipe;
    uint64_t rejected_no_pipe;
    uint64_t rejected_out_of_order;
    uint64_t rejected_full;
}amni_drone_ctx_t;
void amni_drone_init(amni_drone_ctx_t* ctx);
uint32_t amni_drone_pipeline(amni_drone_ctx_t* ctx, const char* name);
int amni_drone_add_step(amni_drone_ctx_t* ctx, uint32_t pipe_id, const char* step);
int amni_drone_run_step(amni_drone_ctx_t* ctx, uint32_t pipe_id, uint32_t seq);
#endif
