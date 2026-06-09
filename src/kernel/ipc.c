#include <string.h>
#include "amni_core/ipc.h"

void amni_ipc_init(amni_ipc_ctx_t* ctx) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->next_pipe_id = 1;
    ctx->next_shm_id = 1;
    ctx->next_msgq_id = 1;
}

/* ---- Pipes ---- */

uint32_t amni_pipe_create(amni_ipc_ctx_t* ctx, uint32_t reader_pid, uint32_t writer_pid) {
    if (!ctx || ctx->pipe_count >= AMNI_IPC_MAX_PIPES) return AMNI_IPC_INVALID_ID;
    amni_pipe_t* p = &ctx->pipes[ctx->pipe_count++];
    memset(p, 0, sizeof(*p));
    p->id = ctx->next_pipe_id++;
    p->reader_pid = reader_pid;
    p->writer_pid = writer_pid;
    p->open_read = 1;
    p->open_write = 1;
    return p->id;
}

static amni_pipe_t* pipe_get(amni_ipc_ctx_t* ctx, uint32_t pipe_id) {
    for (uint32_t i = 0; i < ctx->pipe_count; i++)
        if (ctx->pipes[i].id == pipe_id) return &ctx->pipes[i];
    return 0;
}

int amni_pipe_write(amni_ipc_ctx_t* ctx, uint32_t pipe_id, const uint8_t* data, uint32_t len) {
    if (!ctx || !data || !len) return 0;
    amni_pipe_t* p = pipe_get(ctx, pipe_id);
    if (!p || !p->open_write) return 0;
    uint32_t written = 0;
    for (uint32_t i = 0; i < len && p->count < AMNI_IPC_PIPE_BUF; i++) {
        p->buf[p->write_pos] = data[i];
        p->write_pos = (p->write_pos + 1) % AMNI_IPC_PIPE_BUF;
        p->count++;
        written++;
    }
    return (int)written;
}

int amni_pipe_read(amni_ipc_ctx_t* ctx, uint32_t pipe_id, uint8_t* buf, uint32_t len) {
    if (!ctx || !buf || !len) return 0;
    amni_pipe_t* p = pipe_get(ctx, pipe_id);
    if (!p || !p->open_read) return 0;
    uint32_t read_count = 0;
    for (uint32_t i = 0; i < len && p->count > 0; i++) {
        buf[i] = p->buf[p->read_pos];
        p->read_pos = (p->read_pos + 1) % AMNI_IPC_PIPE_BUF;
        p->count--;
        read_count++;
    }
    return (int)read_count;
}

void amni_pipe_close(amni_ipc_ctx_t* ctx, uint32_t pipe_id, uint8_t close_read, uint8_t close_write) {
    if (!ctx) return;
    amni_pipe_t* p = pipe_get(ctx, pipe_id);
    if (!p) return;
    if (close_read) p->open_read = 0;
    if (close_write) p->open_write = 0;
}

/* ---- Shared Memory ---- */

uint32_t amni_shm_create(amni_ipc_ctx_t* ctx, const char* name, uint32_t size,
                         uint32_t owner_pid, uint32_t vram_offset) {
    if (!ctx || ctx->shm_count >= AMNI_IPC_MAX_SHM || !size) return AMNI_IPC_INVALID_ID;
    amni_shm_region_t* s = &ctx->shm_regions[ctx->shm_count++];
    memset(s, 0, sizeof(*s));
    s->id = ctx->next_shm_id++;
    s->size = size;
    s->owner_pid = owner_pid;
    s->vram_offset = vram_offset;
    s->ref_count = 1;
    s->active = 1;
    if (name) {
        strncpy(s->name, name, AMNI_IPC_SHM_NAME_LEN - 1);
        s->name[AMNI_IPC_SHM_NAME_LEN - 1] = '\0';
    }
    return s->id;
}

static amni_shm_region_t* shm_get(amni_ipc_ctx_t* ctx, uint32_t shm_id) {
    for (uint32_t i = 0; i < ctx->shm_count; i++)
        if (ctx->shm_regions[i].id == shm_id && ctx->shm_regions[i].active)
            return &ctx->shm_regions[i];
    return 0;
}

int amni_shm_attach(amni_ipc_ctx_t* ctx, uint32_t shm_id) {
    amni_shm_region_t* s = shm_get(ctx, shm_id);
    if (!s) return 0;
    s->ref_count++;
    return 1;
}

int amni_shm_detach(amni_ipc_ctx_t* ctx, uint32_t shm_id) {
    amni_shm_region_t* s = shm_get(ctx, shm_id);
    if (!s || s->ref_count == 0) return 0;
    s->ref_count--;
    if (s->ref_count == 0) s->active = 0;
    return 1;
}

amni_shm_region_t* amni_shm_find(amni_ipc_ctx_t* ctx, const char* name) {
    if (!ctx || !name) return 0;
    for (uint32_t i = 0; i < ctx->shm_count; i++) {
        amni_shm_region_t* s = &ctx->shm_regions[i];
        if (s->active && strncmp(s->name, name, AMNI_IPC_SHM_NAME_LEN) == 0)
            return s;
    }
    return 0;
}

uint32_t amni_shm_ref_count(amni_ipc_ctx_t* ctx, uint32_t shm_id) {
    amni_shm_region_t* s = shm_get(ctx, shm_id);
    return s ? s->ref_count : 0;
}

/* ---- Message Queues ---- */

uint32_t amni_msgq_create(amni_ipc_ctx_t* ctx, uint32_t owner_pid) {
    if (!ctx || ctx->msgq_count >= AMNI_IPC_MAX_MSGQ) return AMNI_IPC_INVALID_ID;
    amni_msgq_t* q = &ctx->msgqs[ctx->msgq_count++];
    memset(q, 0, sizeof(*q));
    q->id = ctx->next_msgq_id++;
    q->owner_pid = owner_pid;
    q->active = 1;
    return q->id;
}

static amni_msgq_t* msgq_get(amni_ipc_ctx_t* ctx, uint32_t msgq_id) {
    for (uint32_t i = 0; i < ctx->msgq_count; i++)
        if (ctx->msgqs[i].id == msgq_id && ctx->msgqs[i].active)
            return &ctx->msgqs[i];
    return 0;
}

int amni_msgq_send(amni_ipc_ctx_t* ctx, uint32_t msgq_id, uint32_t src_pid,
                   uint32_t msg_type, const uint8_t* data, uint32_t len, uint64_t timestamp) {
    if (!ctx) return 0;
    amni_msgq_t* q = msgq_get(ctx, msgq_id);
    if (!q || q->count >= AMNI_IPC_MSGQ_DEPTH) return 0;
    if (len > AMNI_IPC_MSG_MAX_SIZE) len = AMNI_IPC_MSG_MAX_SIZE;

    amni_msg_t* m = &q->msgs[q->tail];
    m->src_pid = src_pid;
    m->msg_type = msg_type;
    m->data_len = len;
    m->timestamp = timestamp;
    if (data && len > 0) memcpy(m->data, data, len);
    q->tail = (q->tail + 1) % AMNI_IPC_MSGQ_DEPTH;
    q->count++;
    return 1;
}

int amni_msgq_recv(amni_ipc_ctx_t* ctx, uint32_t msgq_id, amni_msg_t* out_msg) {
    if (!ctx || !out_msg) return 0;
    amni_msgq_t* q = msgq_get(ctx, msgq_id);
    if (!q || q->count == 0) return 0;

    *out_msg = q->msgs[q->head];
    q->head = (q->head + 1) % AMNI_IPC_MSGQ_DEPTH;
    q->count--;
    return 1;
}

uint32_t amni_msgq_pending(const amni_ipc_ctx_t* ctx, uint32_t msgq_id) {
    if (!ctx) return 0;
    for (uint32_t i = 0; i < ctx->msgq_count; i++)
        if (ctx->msgqs[i].id == msgq_id && ctx->msgqs[i].active)
            return ctx->msgqs[i].count;
    return 0;
}

int amni_msgq_destroy(amni_ipc_ctx_t* ctx, uint32_t msgq_id) {
    amni_msgq_t* q = msgq_get(ctx, msgq_id);
    if (!q) return 0;
    q->active = 0;
    return 1;
}
