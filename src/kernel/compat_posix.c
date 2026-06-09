#include <string.h>
#include "amni_core/compat_posix.h"

void amni_posix_init(amni_posix_ctx_t* ctx, uint32_t pid, uint32_t ppid) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->pid = pid;
    ctx->ppid = ppid;
    ctx->uid = 0;
    ctx->gid = 0;
    ctx->umask = 0022;

    /* Pre-allocate stdin/stdout/stderr */
    ctx->fds[0].type = AMNI_FD_DEVNULL; ctx->fds[0].in_use = 1; ctx->fds[0].flags = 0;
    ctx->fds[1].type = AMNI_FD_DEVNULL; ctx->fds[1].in_use = 1; ctx->fds[1].flags = 1;
    ctx->fds[2].type = AMNI_FD_DEVNULL; ctx->fds[2].in_use = 1; ctx->fds[2].flags = 1;
    ctx->fd_count = 3;
}

int32_t amni_posix_fd_alloc(amni_posix_ctx_t* ctx, amni_fd_type_t type,
                            uint32_t internal_id, uint32_t flags) {
    if (!ctx) return AMNI_POSIX_INVALID_FD;
    for (uint32_t i = 0; i < AMNI_POSIX_MAX_FDS; i++) {
        if (!ctx->fds[i].in_use) {
            ctx->fds[i].type = type;
            ctx->fds[i].internal_id = internal_id;
            ctx->fds[i].flags = flags;
            ctx->fds[i].offset = 0;
            ctx->fds[i].in_use = 1;
            ctx->fds[i].close_on_exec = 0;
            ctx->fd_count++;
            return (int32_t)i;
        }
    }
    ctx->last_errno = AMNI_EMFILE;
    return AMNI_POSIX_INVALID_FD;
}

int amni_posix_fd_close(amni_posix_ctx_t* ctx, int32_t fd) {
    if (!ctx || fd < 0 || (uint32_t)fd >= AMNI_POSIX_MAX_FDS || !ctx->fds[fd].in_use) {
        if (ctx) ctx->last_errno = AMNI_EBADF;
        return -1;
    }
    ctx->fds[fd].in_use = 0;
    ctx->fds[fd].type = AMNI_FD_FREE;
    ctx->fd_count--;
    return 0;
}

amni_posix_fd_t* amni_posix_fd_get(amni_posix_ctx_t* ctx, int32_t fd) {
    if (!ctx || fd < 0 || (uint32_t)fd >= AMNI_POSIX_MAX_FDS || !ctx->fds[fd].in_use)
        return 0;
    return &ctx->fds[fd];
}

int32_t amni_posix_fd_dup(amni_posix_ctx_t* ctx, int32_t oldfd, int32_t newfd) {
    if (!ctx) return AMNI_POSIX_INVALID_FD;
    amni_posix_fd_t* old = amni_posix_fd_get(ctx, oldfd);
    if (!old) { ctx->last_errno = AMNI_EBADF; return AMNI_POSIX_INVALID_FD; }

    if (newfd >= 0 && (uint32_t)newfd < AMNI_POSIX_MAX_FDS) {
        /* dup2: close newfd if open, then copy */
        if (ctx->fds[newfd].in_use) amni_posix_fd_close(ctx, newfd);
        ctx->fds[newfd] = *old;
        ctx->fds[newfd].close_on_exec = 0;
        ctx->fd_count++;
        return newfd;
    }
    /* dup: find lowest free fd */
    return amni_posix_fd_alloc(ctx, old->type, old->internal_id, old->flags);
}

int32_t amni_posix_open(amni_posix_ctx_t* ctx, const char* path, uint32_t flags) {
    if (!ctx || !path) { if (ctx) ctx->last_errno = AMNI_EINVAL; return AMNI_POSIX_INVALID_FD; }

    /* Check for special paths */
    if (strncmp(path, "/dev/null", 10) == 0)
        return amni_posix_fd_alloc(ctx, AMNI_FD_DEVNULL, 0, flags);
    if (strncmp(path, "/proc/", 6) == 0)
        return amni_posix_fd_alloc(ctx, AMNI_FD_PROCFS, 0, flags);

    /* Regular file — stub: allocate with hash-based ID */
    uint32_t hash = 0;
    for (const char* p = path; *p; p++) hash = hash * 31 + (uint32_t)*p;
    return amni_posix_fd_alloc(ctx, AMNI_FD_FILE, hash & 0xFFFFu, flags);
}

int amni_posix_read(amni_posix_ctx_t* ctx, int32_t fd, uint8_t* buf, uint32_t len) {
    if (!ctx || !buf) return -1;
    amni_posix_fd_t* f = amni_posix_fd_get(ctx, fd);
    if (!f) { ctx->last_errno = AMNI_EBADF; return -1; }
    if (f->type == AMNI_FD_DEVNULL) return 0;
    /* Stub: zero-fill (real impl → gpufs/pipe read) */
    memset(buf, 0, len);
    f->offset += len;
    return (int)len;
}

int amni_posix_write(amni_posix_ctx_t* ctx, int32_t fd, const uint8_t* buf, uint32_t len) {
    if (!ctx || !buf) return -1;
    amni_posix_fd_t* f = amni_posix_fd_get(ctx, fd);
    if (!f) { ctx->last_errno = AMNI_EBADF; return -1; }
    if (f->type == AMNI_FD_DEVNULL) return (int)len; /* /dev/null accepts all */
    /* Stub: accept all (real impl → gpufs/pipe write) */
    f->offset += len;
    return (int)len;
}

int amni_posix_close(amni_posix_ctx_t* ctx, int32_t fd) {
    return amni_posix_fd_close(ctx, fd);
}

int amni_posix_pipe(amni_posix_ctx_t* ctx, int32_t pipefd[2]) {
    if (!ctx || !pipefd) return -1;
    /* Allocate read and write ends */
    static uint32_t pipe_id_gen = 1;
    uint32_t pid = pipe_id_gen++;
    pipefd[0] = amni_posix_fd_alloc(ctx, AMNI_FD_PIPE_READ, pid, 0);
    if (pipefd[0] < 0) return -1;
    pipefd[1] = amni_posix_fd_alloc(ctx, AMNI_FD_PIPE_WRITE, pid, 1);
    if (pipefd[1] < 0) {
        amni_posix_fd_close(ctx, pipefd[0]);
        return -1;
    }
    return 0;
}

int32_t amni_posix_epoll_create(amni_posix_ctx_t* ctx) {
    if (!ctx) return AMNI_POSIX_INVALID_FD;
    return amni_posix_fd_alloc(ctx, AMNI_FD_EPOLL, 0, 0);
}

int amni_posix_epoll_ctl(amni_posix_ctx_t* ctx, int32_t epfd, int op,
                         int32_t fd, uint32_t events) {
    if (!ctx) return -1;
    amni_posix_fd_t* epf = amni_posix_fd_get(ctx, epfd);
    if (!epf || epf->type != AMNI_FD_EPOLL) { ctx->last_errno = AMNI_EBADF; return -1; }

    if (op == 1) { /* EPOLL_CTL_ADD */
        if (ctx->epoll_count >= AMNI_POSIX_MAX_EPOLL_FDS) { ctx->last_errno = AMNI_ENOMEM; return -1; }
        amni_epoll_entry_t* e = &ctx->epoll_fds[ctx->epoll_count++];
        e->fd = fd;
        e->events = events;
        e->active = 1;
        return 0;
    } else if (op == 2) { /* EPOLL_CTL_DEL */
        for (uint32_t i = 0; i < ctx->epoll_count; i++) {
            if (ctx->epoll_fds[i].fd == fd && ctx->epoll_fds[i].active) {
                ctx->epoll_fds[i].active = 0;
                return 0;
            }
        }
        ctx->last_errno = AMNI_ENOENT;
        return -1;
    }
    ctx->last_errno = AMNI_EINVAL;
    return -1;
}

uint64_t amni_linux_syscall_dispatch(amni_posix_ctx_t* ctx, uint32_t syscall_num,
                                     uint64_t a1, uint64_t a2, uint64_t a3,
                                     uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a4; (void)a5; (void)a6;
    if (!ctx) return (uint64_t)-1;
    switch (syscall_num) {
        case LINUX_SYS_OPEN:
            return (uint64_t)amni_posix_open(ctx, (const char*)(uintptr_t)a1, (uint32_t)a2);
        case LINUX_SYS_READ:
            return (uint64_t)amni_posix_read(ctx, (int32_t)a1, (uint8_t*)(uintptr_t)a2, (uint32_t)a3);
        case LINUX_SYS_WRITE:
            return (uint64_t)amni_posix_write(ctx, (int32_t)a1, (const uint8_t*)(uintptr_t)a2, (uint32_t)a3);
        case LINUX_SYS_CLOSE:
            return (uint64_t)amni_posix_close(ctx, (int32_t)a1);
        case LINUX_SYS_PIPE: {
            int32_t pipefd[2];
            int r = amni_posix_pipe(ctx, pipefd);
            if (r == 0 && a1) {
                int32_t* out = (int32_t*)(uintptr_t)a1;
                out[0] = pipefd[0];
                out[1] = pipefd[1];
            }
            return (uint64_t)r;
        }
        case LINUX_SYS_GETPID:
            return ctx->pid;
        case LINUX_SYS_GETPPID:
            return ctx->ppid;
        case LINUX_SYS_EXIT:
            return 0; /* process exit stub */
        case LINUX_SYS_EPOLL_CREATE:
            return (uint64_t)amni_posix_epoll_create(ctx);
        case LINUX_SYS_EPOLL_CTL:
            return (uint64_t)amni_posix_epoll_ctl(ctx, (int32_t)a1, (int)a2, (int32_t)a3, (uint32_t)a4);
        default:
            ctx->last_errno = AMNI_ENOSYS;
            return (uint64_t)-1;
    }
}
