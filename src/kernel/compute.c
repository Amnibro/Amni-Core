#include <string.h>
#include "amni_core/compute.h"
#include "amni_core/constants.h"

void amni_compute_init(amni_compute_ctx_t* ctx) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->next_dispatch_id = 1;
    ctx->next_kernel_id = 1;
}

uint32_t amni_compute_load_kernel(amni_compute_ctx_t* ctx, const char* name,
    uint32_t code_vram_offset, uint32_t code_size,
    uint32_t sgpr_count, uint32_t vgpr_count,
    uint32_t lds_size, uint32_t wavefront_size) {
    if (!ctx || ctx->kernel_count >= AMNI_MAX_KERNELS) return 0;
    if (wavefront_size != 32 && wavefront_size != 64) return 0;

    amni_gpu_kernel_t* k = &ctx->kernels[ctx->kernel_count];
    k->id = ctx->next_kernel_id++;
    strncpy(k->name, name ? name : "unnamed", AMNI_KERNEL_NAME_LEN - 1);
    k->name[AMNI_KERNEL_NAME_LEN - 1] = '\0';
    k->code_vram_offset = code_vram_offset;
    k->code_size = code_size;
    k->sgpr_count = sgpr_count;
    k->vgpr_count = vgpr_count;
    k->lds_size = lds_size;
    k->scratch_size = 0;
    k->wavefront_size = wavefront_size;
    k->state = AMNI_KERNEL_STATE_READY;
    ctx->kernel_count++;
    return k->id;
}

amni_gpu_kernel_t* amni_compute_get_kernel(amni_compute_ctx_t* ctx, uint32_t kernel_id) {
    if (!ctx) return 0;
    for (uint32_t i = 0; i < ctx->kernel_count; i++) {
        if (ctx->kernels[i].id == kernel_id &&
            ctx->kernels[i].state != AMNI_KERNEL_STATE_FREE)
            return &ctx->kernels[i];
    }
    return 0;
}

int amni_compute_unload_kernel(amni_compute_ctx_t* ctx, uint32_t kernel_id) {
    amni_gpu_kernel_t* k = amni_compute_get_kernel(ctx, kernel_id);
    if (!k) return 0;
    k->state = AMNI_KERNEL_STATE_FREE;
    return 1;
}

uint32_t amni_compute_dispatch(amni_compute_ctx_t* ctx, uint32_t kernel_id,
    amni_hal_dim3_t grid, amni_hal_dim3_t block,
    uint32_t args_vram_offset, uint32_t args_size,
    uint32_t owner_pid, uint64_t tick) {
    if (!ctx) return 0;
    /* Verify kernel exists and is ready */
    amni_gpu_kernel_t* k = amni_compute_get_kernel(ctx, kernel_id);
    if (!k || k->state != AMNI_KERNEL_STATE_READY) return 0;

    /* Check queue capacity */
    uint32_t used = (ctx->dispatch_tail >= ctx->dispatch_head)
        ? (ctx->dispatch_tail - ctx->dispatch_head)
        : (AMNI_MAX_DISPATCH_QUEUE - ctx->dispatch_head + ctx->dispatch_tail);
    if (used >= AMNI_MAX_DISPATCH_QUEUE - 1) return 0;

    amni_dispatch_entry_t* e = &ctx->dispatch_queue[ctx->dispatch_tail];
    e->dispatch_id = ctx->next_dispatch_id++;
    e->kernel_id = kernel_id;
    e->grid = grid;
    e->block = block;
    e->args_vram_offset = args_vram_offset;
    e->args_size = args_size;
    e->state = AMNI_DISPATCH_PENDING;
    e->submit_tick = tick;
    e->complete_tick = 0;
    e->owner_pid = owner_pid;

    ctx->dispatch_tail = (ctx->dispatch_tail + 1) % AMNI_MAX_DISPATCH_QUEUE;
    ctx->total_dispatches++;
    return e->dispatch_id;
}

int amni_compute_emit_pm4(amni_compute_ctx_t* ctx, ring_buffer_t* ring,
    uint32_t dispatch_id) {
    if (!ctx || !ring) return 0;

    amni_dispatch_entry_t* e = amni_compute_get_dispatch(ctx, dispatch_id);
    if (!e || e->state != AMNI_DISPATCH_PENDING) return 0;

    amni_gpu_kernel_t* k = amni_compute_get_kernel(ctx, e->kernel_id);
    if (!k) return 0;

    /* PM4 packet: SET_SH_REG to load kernel address + config
       Format: header(type3) | reg_offset | value */
    uint32_t set_sh_header = (3u << 30) | (PM4_SET_SH_REG << 8) | 2u; /* 2 body dwords */
    uint32_t pkt_set_sh[3] = {
        set_sh_header,
        k->code_vram_offset,   /* kernel code base */
        (k->sgpr_count << 16) | k->vgpr_count  /* register config */
    };
    if (!ring_push_packet(ring, pkt_set_sh, 3)) return 0;

    /* PM4 packet: DISPATCH_DIRECT with grid dimensions
       Format: header | dim_x | dim_y | dim_z | initiator */
    uint32_t dispatch_header = (3u << 30) | (PM4_DISPATCH_DIRECT << 8) | 4u;
    uint32_t pkt_dispatch[5] = {
        dispatch_header,
        e->grid.x,
        e->grid.y,
        e->grid.z,
        1u /* initiator: compute */
    };
    if (!ring_push_packet(ring, pkt_dispatch, 5)) return 0;

    /* PM4 packet: EVENT_WRITE for fence/completion signal
       Format: header | event_type | address_lo | address_hi */
    uint32_t event_header = (3u << 30) | (PM4_EVENT_WRITE << 8) | 2u;
    uint32_t pkt_event[3] = {
        event_header,
        dispatch_id,  /* use dispatch_id as fence value */
        0u            /* reserved */
    };
    if (!ring_push_packet(ring, pkt_event, 3)) return 0;

    e->state = AMNI_DISPATCH_SUBMITTED;
    return 1;
}

int amni_compute_complete(amni_compute_ctx_t* ctx, uint32_t dispatch_id, uint64_t tick) {
    amni_dispatch_entry_t* e = amni_compute_get_dispatch(ctx, dispatch_id);
    if (!e) return 0;
    if (e->state != AMNI_DISPATCH_SUBMITTED && e->state != AMNI_DISPATCH_PENDING) return 0;
    e->state = AMNI_DISPATCH_COMPLETE;
    e->complete_tick = tick;
    ctx->total_completed++;
    return 1;
}

amni_dispatch_entry_t* amni_compute_get_dispatch(amni_compute_ctx_t* ctx, uint32_t dispatch_id) {
    if (!ctx || !dispatch_id) return 0;
    /* Search the circular queue */
    for (uint32_t i = 0; i < AMNI_MAX_DISPATCH_QUEUE; i++) {
        if (ctx->dispatch_queue[i].dispatch_id == dispatch_id)
            return &ctx->dispatch_queue[i];
    }
    return 0;
}

uint32_t amni_compute_pending_count(const amni_compute_ctx_t* ctx) {
    if (!ctx) return 0;
    uint32_t count = 0;
    for (uint32_t i = 0; i < AMNI_MAX_DISPATCH_QUEUE; i++) {
        if (ctx->dispatch_queue[i].dispatch_id != 0 &&
            (ctx->dispatch_queue[i].state == AMNI_DISPATCH_PENDING ||
             ctx->dispatch_queue[i].state == AMNI_DISPATCH_SUBMITTED))
            count++;
    }
    return count;
}

uint32_t amni_compute_kernel_count(const amni_compute_ctx_t* ctx) {
    if (!ctx) return 0;
    uint32_t count = 0;
    for (uint32_t i = 0; i < ctx->kernel_count; i++) {
        if (ctx->kernels[i].state != AMNI_KERNEL_STATE_FREE) count++;
    }
    return count;
}
