#ifndef AMNI_CORE_COMPUTE_H
#define AMNI_CORE_COMPUTE_H
#include <stdint.h>
#include "amni_core/hal.h"
#include "amni_core/ring.h"

#define AMNI_MAX_KERNELS        128u
#define AMNI_MAX_DISPATCH_QUEUE 256u
#define AMNI_KERNEL_NAME_LEN    32u

typedef enum {
    AMNI_KERNEL_STATE_FREE = 0,
    AMNI_KERNEL_STATE_LOADED,
    AMNI_KERNEL_STATE_READY,
    AMNI_KERNEL_STATE_ERROR
} amni_kernel_state_t;

typedef struct {
    uint32_t id;
    char name[AMNI_KERNEL_NAME_LEN];
    uint32_t code_vram_offset;
    uint32_t code_size;
    uint32_t sgpr_count;        /* scalar GPRs */
    uint32_t vgpr_count;        /* vector GPRs */
    uint32_t lds_size;          /* local data share bytes */
    uint32_t scratch_size;      /* per-lane scratch */
    uint32_t wavefront_size;    /* 32 or 64 */
    amni_kernel_state_t state;
} amni_gpu_kernel_t;

typedef enum {
    AMNI_DISPATCH_PENDING = 0,
    AMNI_DISPATCH_SUBMITTED,
    AMNI_DISPATCH_COMPLETE,
    AMNI_DISPATCH_ERROR
} amni_dispatch_state_t;

typedef struct {
    uint32_t dispatch_id;
    uint32_t kernel_id;
    amni_hal_dim3_t grid;
    amni_hal_dim3_t block;
    uint32_t args_vram_offset;
    uint32_t args_size;
    amni_dispatch_state_t state;
    uint64_t submit_tick;
    uint64_t complete_tick;
    uint32_t owner_pid;
} amni_dispatch_entry_t;

typedef struct {
    amni_gpu_kernel_t kernels[AMNI_MAX_KERNELS];
    amni_dispatch_entry_t dispatch_queue[AMNI_MAX_DISPATCH_QUEUE];
    uint32_t kernel_count;
    uint32_t dispatch_head;
    uint32_t dispatch_tail;
    uint32_t next_dispatch_id;
    uint32_t next_kernel_id;
    uint64_t total_dispatches;
    uint64_t total_completed;
} amni_compute_ctx_t;

/* Context lifecycle */
void amni_compute_init(amni_compute_ctx_t* ctx);

/* Kernel management */
uint32_t amni_compute_load_kernel(amni_compute_ctx_t* ctx, const char* name,
    uint32_t code_vram_offset, uint32_t code_size,
    uint32_t sgpr_count, uint32_t vgpr_count,
    uint32_t lds_size, uint32_t wavefront_size);
amni_gpu_kernel_t* amni_compute_get_kernel(amni_compute_ctx_t* ctx, uint32_t kernel_id);
int amni_compute_unload_kernel(amni_compute_ctx_t* ctx, uint32_t kernel_id);

/* Dispatch */
uint32_t amni_compute_dispatch(amni_compute_ctx_t* ctx, uint32_t kernel_id,
    amni_hal_dim3_t grid, amni_hal_dim3_t block,
    uint32_t args_vram_offset, uint32_t args_size,
    uint32_t owner_pid, uint64_t tick);

/* PM4 command emission into ring buffer */
int amni_compute_emit_pm4(amni_compute_ctx_t* ctx, ring_buffer_t* ring,
    uint32_t dispatch_id);

/* Completion */
int amni_compute_complete(amni_compute_ctx_t* ctx, uint32_t dispatch_id, uint64_t tick);
amni_dispatch_entry_t* amni_compute_get_dispatch(amni_compute_ctx_t* ctx, uint32_t dispatch_id);

/* Queries */
uint32_t amni_compute_pending_count(const amni_compute_ctx_t* ctx);
uint32_t amni_compute_kernel_count(const amni_compute_ctx_t* ctx);

#endif
