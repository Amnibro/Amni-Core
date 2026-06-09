#include <string.h>
#include "amni_core/compat_darwin.h"

void amni_darwin_init(amni_darwin_ctx_t* ctx, uint32_t pid, uint32_t ppid) {
    memset(ctx, 0, sizeof(*ctx));
    amni_posix_init(&ctx->posix, pid, ppid);
    ctx->next_port_id = 1;
}

uint32_t amni_mach_port_alloc(amni_darwin_ctx_t* ctx, uint32_t owner_pid) {
    if (!ctx || ctx->port_count >= AMNI_MACH_MAX_PORTS) return AMNI_MACH_INVALID_PORT;
    amni_mach_port_t* p = &ctx->ports[ctx->port_count++];
    memset(p, 0, sizeof(*p));
    p->port_id = ctx->next_port_id++;
    p->owner_pid = owner_pid;
    p->active = 1;
    return p->port_id;
}

int amni_mach_port_dealloc(amni_darwin_ctx_t* ctx, uint32_t port_id) {
    if (!ctx) return 0;
    for (uint32_t i = 0; i < ctx->port_count; i++) {
        if (ctx->ports[i].port_id == port_id && ctx->ports[i].active) {
            ctx->ports[i].active = 0;
            return 1;
        }
    }
    return 0;
}

amni_mach_port_t* amni_mach_port_get(amni_darwin_ctx_t* ctx, uint32_t port_id) {
    if (!ctx) return 0;
    for (uint32_t i = 0; i < ctx->port_count; i++) {
        if (ctx->ports[i].port_id == port_id && ctx->ports[i].active)
            return &ctx->ports[i];
    }
    return 0;
}

/* Simple per-port message buffer (1 message deep for simplicity) */
static amni_mach_msg_t g_mach_msg_buf[AMNI_MACH_MAX_PORTS];
static uint8_t g_mach_msg_pending[AMNI_MACH_MAX_PORTS];

int amni_mach_msg_send(amni_darwin_ctx_t* ctx, uint32_t src_port, uint32_t dst_port,
                       uint32_t msg_id, const uint8_t* data, uint32_t len) {
    if (!ctx) return 0;
    amni_mach_port_t* dst = amni_mach_port_get(ctx, dst_port);
    if (!dst) return 0;

    /* Find slot index for destination port */
    for (uint32_t i = 0; i < ctx->port_count; i++) {
        if (ctx->ports[i].port_id == dst_port) {
            if (g_mach_msg_pending[i]) return 0; /* buffer full */
            amni_mach_msg_t* m = &g_mach_msg_buf[i];
            m->src_port = src_port;
            m->dst_port = dst_port;
            m->msg_id = msg_id;
            if (len > AMNI_MACH_MSG_MAX) len = AMNI_MACH_MSG_MAX;
            if (data && len > 0) memcpy(m->data, data, len);
            m->data_len = len;
            g_mach_msg_pending[i] = 1;
            return 1;
        }
    }
    return 0;
}

int amni_mach_msg_recv(amni_darwin_ctx_t* ctx, uint32_t port_id, amni_mach_msg_t* out) {
    if (!ctx || !out) return 0;
    for (uint32_t i = 0; i < ctx->port_count; i++) {
        if (ctx->ports[i].port_id == port_id && g_mach_msg_pending[i]) {
            *out = g_mach_msg_buf[i];
            g_mach_msg_pending[i] = 0;
            return 1;
        }
    }
    return 0;
}

int32_t amni_kqueue_create(amni_darwin_ctx_t* ctx) {
    if (!ctx) return AMNI_POSIX_INVALID_FD;
    /* kqueue fd is allocated from the posix fd table */
    return amni_posix_fd_alloc(&ctx->posix, AMNI_FD_EPOLL, 0, 0); /* reuse epoll type */
}

int amni_kevent_register(amni_darwin_ctx_t* ctx, int32_t ident, int16_t filter) {
    if (!ctx || ctx->kevent_count >= AMNI_KQUEUE_MAX_EVENTS) return -1;
    amni_kevent_t* e = &ctx->kevents[ctx->kevent_count++];
    e->ident = ident;
    e->filter = filter;
    e->flags = 0;
    e->active = 1;
    return 0;
}

uint64_t amni_darwin_syscall_dispatch(amni_darwin_ctx_t* ctx, uint32_t syscall_num,
                                      uint64_t a1, uint64_t a2, uint64_t a3,
                                      uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a5; (void)a6;
    if (!ctx) return (uint64_t)-1;

    /* Mach traps (class 0x1000000) */
    if ((syscall_num & 0xFF000000u) == 0x01000000u) {
        switch (syscall_num) {
            case MACH_PORT_ALLOCATE:
                return amni_mach_port_alloc(ctx, (uint32_t)a1);
            case MACH_PORT_DEALLOCATE:
                return amni_mach_port_dealloc(ctx, (uint32_t)a1) ? 0 : (uint64_t)-1;
            case MACH_MSG_TRAP:
                /* a1=src_port, a2=dst_port, a3=msg_id, a4=data, a5=len */
                return amni_mach_msg_send(ctx, (uint32_t)a1, (uint32_t)a2,
                    (uint32_t)a3, (const uint8_t*)(uintptr_t)a4, (uint32_t)a5) ? 0 : (uint64_t)-1;
            default:
                return (uint64_t)-1;
        }
    }

    /* UNIX syscalls (class 0x2000000) — delegate to POSIX layer */
    if ((syscall_num & 0xFF000000u) == 0x02000000u) {
        uint32_t unix_num = syscall_num & 0x00FFFFFFu;
        /* Map Darwin unix numbers to Linux numbers (mostly same) */
        switch (unix_num) {
            case 1: return (uint64_t)0; /* exit */
            case 3: return (uint64_t)amni_posix_read(&ctx->posix, (int32_t)a1,
                        (uint8_t*)(uintptr_t)a2, (uint32_t)a3);
            case 4: return (uint64_t)amni_posix_write(&ctx->posix, (int32_t)a1,
                        (const uint8_t*)(uintptr_t)a2, (uint32_t)a3);
            case 5: return (uint64_t)amni_posix_open(&ctx->posix, (const char*)(uintptr_t)a1,
                        (uint32_t)a2);
            case 6: return (uint64_t)amni_posix_close(&ctx->posix, (int32_t)a1);
            case 0x14: return ctx->posix.pid; /* getpid */
            case 0x2A: { /* pipe */
                int32_t pipefd[2];
                int r = amni_posix_pipe(&ctx->posix, pipefd);
                if (r == 0 && a1) {
                    int32_t* out = (int32_t*)(uintptr_t)a1;
                    out[0] = pipefd[0]; out[1] = pipefd[1];
                }
                return (uint64_t)r;
            }
            default:
                ctx->posix.last_errno = AMNI_ENOSYS;
                return (uint64_t)-1;
        }
    }

    return (uint64_t)-1;
}
