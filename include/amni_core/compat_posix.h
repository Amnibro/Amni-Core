#ifndef AMNI_CORE_COMPAT_POSIX_H
#define AMNI_CORE_COMPAT_POSIX_H
#include <stdint.h>

#define AMNI_POSIX_MAX_FDS       256u
#define AMNI_POSIX_MAX_EPOLL_FDS 64u
#define AMNI_POSIX_INVALID_FD    (-1)
#define AMNI_POSIX_PATH_MAX      256u

/* Linux x86_64 syscall numbers (subset) */
#define LINUX_SYS_READ       0u
#define LINUX_SYS_WRITE      1u
#define LINUX_SYS_OPEN       2u
#define LINUX_SYS_CLOSE      3u
#define LINUX_SYS_STAT       4u
#define LINUX_SYS_MMAP       9u
#define LINUX_SYS_MPROTECT   10u
#define LINUX_SYS_MUNMAP     11u
#define LINUX_SYS_BRK        12u
#define LINUX_SYS_PIPE       22u
#define LINUX_SYS_DUP2       33u
#define LINUX_SYS_FORK       57u
#define LINUX_SYS_EXECVE     59u
#define LINUX_SYS_EXIT       60u
#define LINUX_SYS_KILL       62u
#define LINUX_SYS_MKDIR      83u
#define LINUX_SYS_GETPID     39u
#define LINUX_SYS_GETPPID    110u
#define LINUX_SYS_SOCKET     41u
#define LINUX_SYS_CONNECT    42u
#define LINUX_SYS_ACCEPT     43u
#define LINUX_SYS_BIND       49u
#define LINUX_SYS_LISTEN     50u
#define LINUX_SYS_EPOLL_CREATE 213u
#define LINUX_SYS_EPOLL_CTL   233u
#define LINUX_SYS_EPOLL_WAIT  232u

/* errno values */
#define AMNI_ENOENT   2
#define AMNI_EBADF    9
#define AMNI_ENOMEM   12
#define AMNI_EACCES   13
#define AMNI_EINVAL   22
#define AMNI_EMFILE   24
#define AMNI_ENOSYS   38

/* File descriptor types */
typedef enum {
    AMNI_FD_FREE = 0,
    AMNI_FD_FILE,
    AMNI_FD_PIPE_READ,
    AMNI_FD_PIPE_WRITE,
    AMNI_FD_SOCKET,
    AMNI_FD_EPOLL,
    AMNI_FD_DEVNULL,
    AMNI_FD_PROCFS
} amni_fd_type_t;

/* FD table entry */
typedef struct {
    amni_fd_type_t type;
    uint32_t internal_id;   /* amni fd/pipe/socket */
    uint32_t flags;         /* O_RDONLY=0, O_WRONLY=1, O_RDWR=2 */
    uint64_t offset;
    uint8_t  in_use;
    uint8_t  close_on_exec;
} amni_posix_fd_t;

/* Epoll watched fd */
typedef struct {
    int32_t fd;
    uint32_t events;       /* EPOLLIN=1, EPOLLOUT=4, EPOLLERR=8 */
    uint8_t active;
} amni_epoll_entry_t;

/* POSIX compatibility context (per-process) */
typedef struct {
    amni_posix_fd_t fds[AMNI_POSIX_MAX_FDS];
    uint32_t fd_count;
    int32_t last_errno;

    /* Process identity */
    uint32_t pid;
    uint32_t ppid;
    uint32_t uid;
    uint32_t gid;
    uint32_t umask;

    /* brk tracking */
    uint64_t brk_base;
    uint64_t brk_current;

    /* Epoll */
    amni_epoll_entry_t epoll_fds[AMNI_POSIX_MAX_EPOLL_FDS];
    uint32_t epoll_count;

    /* Signal state */
    uint64_t signal_mask;
    uint64_t signal_pending;
} amni_posix_ctx_t;

void amni_posix_init(amni_posix_ctx_t* ctx, uint32_t pid, uint32_t ppid);

/* FD management */
int32_t amni_posix_fd_alloc(amni_posix_ctx_t* ctx, amni_fd_type_t type,
                            uint32_t internal_id, uint32_t flags);
int amni_posix_fd_close(amni_posix_ctx_t* ctx, int32_t fd);
amni_posix_fd_t* amni_posix_fd_get(amni_posix_ctx_t* ctx, int32_t fd);
int32_t amni_posix_fd_dup(amni_posix_ctx_t* ctx, int32_t oldfd, int32_t newfd);

/* POSIX API */
int32_t amni_posix_open(amni_posix_ctx_t* ctx, const char* path, uint32_t flags);
int amni_posix_read(amni_posix_ctx_t* ctx, int32_t fd, uint8_t* buf, uint32_t len);
int amni_posix_write(amni_posix_ctx_t* ctx, int32_t fd, const uint8_t* buf, uint32_t len);
int amni_posix_close(amni_posix_ctx_t* ctx, int32_t fd);
int amni_posix_pipe(amni_posix_ctx_t* ctx, int32_t pipefd[2]);
int32_t amni_posix_epoll_create(amni_posix_ctx_t* ctx);
int amni_posix_epoll_ctl(amni_posix_ctx_t* ctx, int32_t epfd, int op,
                         int32_t fd, uint32_t events);

/* Linux syscall dispatch */
uint64_t amni_linux_syscall_dispatch(amni_posix_ctx_t* ctx, uint32_t syscall_num,
                                     uint64_t a1, uint64_t a2, uint64_t a3,
                                     uint64_t a4, uint64_t a5, uint64_t a6);

#endif
